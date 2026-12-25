/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "sprite.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "decode.h"
#include "log.h"
#include "util.h"

/* Transparent rows at the bottom (or top) edge of a cell. */
static int cell_gap(cairo_surface_t *surf, int x0, int y0, int w, int h,
                    bool from_top)
{
    const unsigned char *data = cairo_image_surface_get_data(surf);
    int stride = cairo_image_surface_get_stride(surf);
    for (int gap = 0; gap < h; gap++) {
        int y = from_top ? y0 + gap : y0 + h - 1 - gap;
        const uint32_t *row =
            (const uint32_t *)(data + (size_t)y * (size_t)stride) + x0;
        for (int x = 0; x < w; x++)
            if (row[x] >> 24)
                return gap;
    }
    return h; /* empty cell */
}

/* Smallest gap over the idle and walk cells (rows 0 and 1: the poses that
 * stand on the ground), in on-screen pixels. */
static int compute_pad(const kk_sheet *s, bool top)
{
    int pad = s->store_h;
    for (int row = 0; row < 2 && row < s->rows; row++)
        for (int col = 0; col < s->cols; col++) {
            int gap = cell_gap(s->pixels, col * s->store_w, row * s->store_h,
                               s->store_w, s->store_h, top);
            if (gap < pad)
                pad = gap;
        }
    if (pad == s->store_h)
        return 0;
    return (int)lround((double)pad * s->cell_h / s->store_h);
}

/* ---- dithering ----------------------------------------------------------- */

/* Share of opaque pixels in a checkerboard: unlike all four sides, like at
 * least three corners. Measured: dithered pony sheets 2.7-19%, most pixel
 * art under 1%. */
#define DITHERED 0.02
/* Real pixel art may dither on purpose (Pokémon wings), but with a short
 * palette (10-14 colours here); pictures squeezed into a GIF have more
 * (27-529). Only those are blended. */
#define PIXEL_ART_COLOURS 16
/* Sum of |dR|+|dG|+|dB| under which two neighbours are "the same colour,
 * dithered"; outlines and eyes are much further apart. */
#define BLEND_DIST 200

static double checker_share(const uint32_t *px, int w, int h)
{
    long opaque = 0, checker = 0;
    for (int y = 1; y < h - 1; y++)
        for (int x = 1; x < w - 1; x++) {
            uint32_t c = px[y * w + x];
            if (!(c >> 24))
                continue;
            opaque++;
            uint32_t n[4] = {px[y * w + x - 1], px[y * w + x + 1], px[(y - 1) * w + x],
                             px[(y + 1) * w + x]};
            uint32_t d[4] = {px[(y - 1) * w + x - 1], px[(y - 1) * w + x + 1],
                             px[(y + 1) * w + x - 1], px[(y + 1) * w + x + 1]};
            bool sides = true;
            for (int i = 0; i < 4 && sides; i++)
                sides = (n[i] >> 24) && n[i] != c;
            int corners = 0;
            for (int i = 0; i < 4; i++)
                corners += d[i] == c;
            checker += sides && corners >= 3;
        }
    return opaque ? (double)checker / (double)opaque : 0;
}

/* Distinct opaque colours, counting up to limit + 1. */
static int colours(const uint32_t *px, int w, int h, int limit)
{
    uint32_t seen[64];
    int n = 0;
    if (limit >= 64)
        limit = 63;
    for (long i = 0; i < (long)w * h && n <= limit; i++) {
        if (!(px[i] >> 24))
            continue;
        int k = 0;
        while (k < n && seen[k] != px[i])
            k++;
        if (k == n)
            seen[n++] = px[i];
    }
    return n;
}

/* Sum of |dR|+|dG|+|dB| between two opaque colours, stopping past the
 * blend limit. */
static bool close_colour(uint32_t a, uint32_t b)
{
    int d = abs((int)(a & 0xff) - (int)(b & 0xff));
    if (d > BLEND_DIST)
        return false;
    d += abs((int)((a >> 8) & 0xff) - (int)((b >> 8) & 0xff));
    if (d > BLEND_DIST)
        return false;
    d += abs((int)((a >> 16) & 0xff) - (int)((b >> 16) & 0xff));
    return d <= BLEND_DIST;
}

/* One pass: each opaque pixel with at least four opaque neighbours of a
 * close colour becomes their average (its own colour counted twice). */
static void blend_pass(const uint32_t *in, uint32_t *out, int w, int h)
{
    memcpy(out, in, (size_t)w * (size_t)h * sizeof *out);
    const int off[8] = {-w - 1, -w, -w + 1, -1, 1, w - 1, w, w + 1};
    for (int y = 1; y < h - 1; y++) {
        const uint32_t *row = in + y * w;
        uint32_t *orow = out + y * w;
        for (int x = 1; x < w - 1; x++) {
            uint32_t c = row[x];
            if ((c >> 24) != 0xff)
                continue;
            /* Flat area: nothing to blend. */
            if (row[x - 1] == c && row[x + 1] == c && row[x - w] == c &&
                row[x + w] == c)
                continue;
            unsigned sr = 2 * ((c >> 16) & 0xff), sg = 2 * ((c >> 8) & 0xff),
                     sb = 2 * (c & 0xff);
            int n = 2;
            const uint32_t *px = row + x;
            for (int i = 0; i < 8; i++) {
                uint32_t v = px[off[i]];
                if ((v >> 24) != 0xff || !close_colour(v, c))
                    continue;
                sr += (v >> 16) & 0xff;
                sg += (v >> 8) & 0xff;
                sb += v & 0xff;
                n++;
            }
            if (n >= 6) /* own colour twice, plus at least four neighbours */
                orow[x] = 0xff000000u | (sr / (unsigned)n) << 16 |
                          (sg / (unsigned)n) << 8 | sb / (unsigned)n;
        }
    }
}

/* Blends the dithering of src in place, if it has some; true if it did. */
static bool dedither(cairo_surface_t *src)
{
    if (cairo_image_surface_get_format(src) != CAIRO_FORMAT_ARGB32)
        return false;
    cairo_surface_flush(src);
    int w = cairo_image_surface_get_width(src), h = cairo_image_surface_get_height(src);
    int stride = cairo_image_surface_get_stride(src);
    unsigned char *data = cairo_image_surface_get_data(src);
    uint32_t *a = malloc((size_t)w * (size_t)h * sizeof *a);
    uint32_t *b = malloc((size_t)w * (size_t)h * sizeof *b);
    bool done = false;
    if (a && b) {
        for (int y = 0; y < h; y++)
            memcpy(a + (size_t)y * (size_t)w, data + (size_t)y * (size_t)stride,
                   (size_t)w * sizeof *a);
        bool transparent = false;
        for (long i = 0; i < (long)w * h && !transparent; i++)
            transparent = (a[i] >> 24) != 0xff;
        if (transparent && checker_share(a, w, h) >= DITHERED &&
            colours(a, w, h, PIXEL_ART_COLOURS) > PIXEL_ART_COLOURS) {
            blend_pass(a, b, w, h);
            blend_pass(b, a, w, h);
            for (int y = 0; y < h; y++)
                memcpy(data + (size_t)y * (size_t)stride, a + (size_t)y * (size_t)w,
                       (size_t)w * sizeof *a);
            cairo_surface_mark_dirty(src);
            done = true;
        }
    }
    free(a);
    free(b);
    return done;
}

/* ---- storing ------------------------------------------------------------- */

/* Copies the cells in use into a store_w x store_h grid, scaling every cell
 * on its own (EXTEND_PAD on a sub-surface) so bilinear filtering never
 * bleeds pixels from the neighbouring cells. With grow > 1 (pixel art at a
 * fractional scale), each cell is first enlarged grow times with nearest. */
static cairo_surface_t *store_sheet(cairo_surface_t *src, const kk_sheet *s,
                                    int frame_w, int frame_h, bool smooth, int grow)
{
    cairo_surface_t *dst = cairo_image_surface_create(
        CAIRO_FORMAT_ARGB32, s->cols * s->store_w, s->rows * s->store_h);
    if (!smooth && grow == 1 && s->store_w == frame_w &&
        s->store_h == frame_h) {
        /* Kept 1x: the cells in use are a plain crop of the source. */
        cairo_surface_flush(src);
        cairo_surface_flush(dst);
        const unsigned char *from = cairo_image_surface_get_data(src);
        unsigned char *to = cairo_image_surface_get_data(dst);
        int from_stride = cairo_image_surface_get_stride(src);
        int to_stride = cairo_image_surface_get_stride(dst);
        for (int y = 0; y < s->rows * frame_h; y++)
            memcpy(to + (size_t)y * (size_t)to_stride,
                   from + (size_t)y * (size_t)from_stride,
                   (size_t)(s->cols * frame_w) * 4);
        cairo_surface_mark_dirty(dst);
        return dst;
    }
    cairo_t *cr = cairo_create(dst);
    double sx = (double)s->store_w / frame_w, sy = (double)s->store_h / frame_h;

    for (int row = 0; row < s->rows; row++)
        for (int col = 0; col < s->cols; col++) {
            cairo_surface_t *cell = cairo_surface_create_for_rectangle(
                src, col * frame_w, row * frame_h, frame_w, frame_h);
            if (grow > 1) {
                cairo_surface_t *big = cairo_image_surface_create(
                    CAIRO_FORMAT_ARGB32, frame_w * grow, frame_h * grow);
                cairo_t *bc = cairo_create(big);
                cairo_scale(bc, grow, grow);
                cairo_set_source_surface(bc, cell, 0, 0);
                cairo_pattern_set_filter(cairo_get_source(bc), CAIRO_FILTER_NEAREST);
                cairo_paint(bc);
                cairo_destroy(bc);
                cairo_surface_destroy(cell);
                cell = big;
            }
            cairo_save(cr);
            cairo_rectangle(cr, col * s->store_w, row * s->store_h, s->store_w,
                            s->store_h);
            cairo_clip(cr);
            cairo_translate(cr, col * s->store_w, row * s->store_h);
            cairo_scale(cr, sx / grow, sy / grow);
            cairo_set_source_surface(cr, cell, 0, 0);
            cairo_pattern_t *p = cairo_get_source(cr);
            cairo_pattern_set_extend(p, CAIRO_EXTEND_PAD);
            cairo_pattern_set_filter(p, smooth ? CAIRO_FILTER_GOOD
                                               : CAIRO_FILTER_NEAREST);
            cairo_paint(cr);
            cairo_restore(cr);
            cairo_surface_destroy(cell);
        }
    cairo_destroy(cr);
    return dst;
}

/* Rounded the same way the decoder below premultiplies, so a palette
 * colour still matches the pixels it came from. */
static uint32_t premultiply(uint32_t c)
{
    uint32_t a = c >> 24;
    if (a == 0xff)
        return c;
    if (a == 0)
        return 0;
    /* (v * a + 127) / 255 without dividing, exact for bytes. */
    uint32_t r = ((c >> 16) & 0xff) * a + 128;
    uint32_t g = ((c >> 8) & 0xff) * a + 128;
    uint32_t b = (c & 0xff) * a + 128;
    r = (r + (r >> 8)) >> 8;
    g = (g + (g >> 8)) >> 8;
    b = (b + (b >> 8)) >> 8;
    return a << 24 | r << 16 | g << 8 | b;
}

/* cairo pixels are premultiplied ARGB32: compare in that form. */
static void apply_recolor(cairo_surface_t *surf, const kk_recolor *rc)
{
    /* from -> to in a small open-addressing table: one probe a pixel
     * instead of comparing against every palette colour. */
    enum { SLOTS = 128 };
    uint32_t from[SLOTS], to[SLOTS];
    bool used[SLOTS] = {false};
    int n = rc->n < 32 ? rc->n : 32;
    for (int i = 0; i < n; i++) {
        uint32_t f = premultiply(rc->from[i]);
        int slot = (int)((f * 2654435761u) >> 25) & (SLOTS - 1);
        while (used[slot] && from[slot] != f)
            slot = (slot + 1) & (SLOTS - 1);
        used[slot] = true;
        from[slot] = f;
        to[slot] = premultiply(rc->to[i]);
    }
    cairo_surface_flush(surf);
    unsigned char *data = cairo_image_surface_get_data(surf);
    int stride = cairo_image_surface_get_stride(surf);
    int w = cairo_image_surface_get_width(surf);
    int h = cairo_image_surface_get_height(surf);
    for (int y = 0; y < h; y++) {
        uint32_t *row = (uint32_t *)(data + (size_t)y * (size_t)stride);
        for (int x = 0; x < w; x++) {
            if (!(row[x] >> 24))
                continue;
            int slot = (int)((row[x] * 2654435761u) >> 25) & (SLOTS - 1);
            while (used[slot] && from[slot] != row[x])
                slot = (slot + 1) & (SLOTS - 1);
            if (used[slot])
                row[x] = to[slot];
        }
    }
    cairo_surface_mark_dirty(surf);
}

/* The PNG as a premultiplied ARGB32 surface, or NULL. The vendored decoder
 * (stb_image, as for overlay pictures) measured about 3.5x faster than
 * Cairo's PNG reader on avatar sheets, and decoding is nearly all of a
 * sheet's loading time, so it is what keeps a first appearance from
 * hitching; Cairo stays as the fallback for anything it refuses. */
static cairo_surface_t *decode_png(const char *png)
{
    size_t len;
    char *data = kk_read_file(png, &len);
    if (data) {
        int w, h, frames, *delays;
        unsigned char *px =
            kk_decode_image((const unsigned char *)data, len, &w, &h, &frames,
                            &delays);
        free(data);
        kk_decode_image_free(delays);
        if (px && w > 0 && h > 0 && (long)w * h <= 64L * 1024 * 1024) {
            cairo_surface_t *surf =
                cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
            if (cairo_surface_status(surf) == CAIRO_STATUS_SUCCESS) {
                cairo_surface_flush(surf);
                unsigned char *dst = cairo_image_surface_get_data(surf);
                int stride = cairo_image_surface_get_stride(surf);
                for (int y = 0; y < h; y++) {
                    uint32_t *row =
                        (uint32_t *)(void *)(dst + (size_t)y * (size_t)stride);
                    const unsigned char *q = px + (size_t)y * (size_t)w * 4;
                    for (int x = 0; x < w; x++, q += 4)
                        row[x] = premultiply((uint32_t)q[3] << 24 |
                                             (uint32_t)q[0] << 16 |
                                             (uint32_t)q[1] << 8 | q[2]);
                }
                cairo_surface_mark_dirty(surf);
                kk_decode_image_free(px);
                return surf;
            }
            cairo_surface_destroy(surf);
        }
        kk_decode_image_free(px);
    }
    cairo_surface_t *surf = cairo_image_surface_create_from_png(png);
    if (cairo_surface_status(surf) != CAIRO_STATUS_SUCCESS) {
        kk_log_warn("%s: %s", png,
                    cairo_status_to_string(cairo_surface_status(surf)));
        cairo_surface_destroy(surf);
        return NULL;
    }
    return surf;
}

static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6;
}

int kk_sheet_load(kk_sheet *s, const char *png, int frame_w, int frame_h,
                  double scale, bool smooth, int max_rows, int max_cols,
                  const kk_recolor *recolor)
{
    memset(s, 0, sizeof *s);
    if (frame_w <= 0 || frame_h <= 0 || scale <= 0.0)
        return -1;

    double t0 = now_ms();
    cairo_surface_t *src = decode_png(png);
    if (!src)
        return -1;
    if (recolor && recolor->n > 0 &&
        cairo_image_surface_get_format(src) == CAIRO_FORMAT_ARGB32)
        apply_recolor(src, recolor);

    /* Some sheets carry a few extra pixels: ignore partial cells. */
    s->cols = cairo_image_surface_get_width(src) / frame_w;
    s->rows = cairo_image_surface_get_height(src) / frame_h;
    if (max_cols > 0 && s->cols > max_cols)
        s->cols = max_cols;
    if (max_rows > 0 && s->rows > max_rows)
        s->rows = max_rows;
    s->cell_w = (int)lround(frame_w * scale);
    s->cell_h = (int)lround(frame_h * scale);
    if (s->cols < 1 || s->rows < 1 || s->cell_w < 1 || s->cell_h < 1) {
        kk_log_warn("%s: imagem menor que um quadro de %dx%d", png, frame_w,
                    frame_h);
        cairo_surface_destroy(src);
        return -1;
    }

    /* Pixel art that is dithered, or at a fractional scale, is pre-scaled
     * smoothly (see sprite.h). */
    int grow = 1;
    if (!smooth && dedither(src)) {
        s->dedithered = true;
        smooth = true;
    } else if (!smooth && fabs(scale - lround(scale)) > 0.01) {
        grow = (int)ceil(scale);
        smooth = true;
    }
    s->store_w = smooth ? s->cell_w : frame_w;
    s->store_h = smooth ? s->cell_h : frame_h;
    s->exact = !smooth && grow == 1;
    s->pixels = store_sheet(src, s, frame_w, frame_h, smooth, grow);
    cairo_surface_destroy(src);
    cairo_surface_flush(s->pixels);
    s->foot_pad = compute_pad(s, false);
    s->head_pad = compute_pad(s, true);
    double ms = now_ms() - t0;
    if (ms > 10.0) /* over a third of a 30 fps frame: worth knowing */
        kk_log_info("folha %s demorou %.0f ms para carregar", png, ms);
    return 0;
}

int kk_sheet_recolor_copy(kk_sheet *dst, const kk_sheet *src,
                          const kk_recolor *recolor)
{
    memset(dst, 0, sizeof *dst);
    if (!src->exact || !src->pixels)
        return -1;
    int w = cairo_image_surface_get_width(src->pixels);
    int h = cairo_image_surface_get_height(src->pixels);
    cairo_surface_t *copy = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    if (cairo_surface_status(copy) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(copy);
        return -1;
    }
    cairo_t *cr = cairo_create(copy);
    cairo_set_source_surface(cr, src->pixels, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    cairo_paint(cr);
    cairo_destroy(cr);
    if (recolor && recolor->n > 0)
        apply_recolor(copy, recolor);
    *dst = *src;
    dst->pixels = copy;
    return 0;
}

void kk_sheet_free(kk_sheet *s)
{
    if (s->pixels)
        cairo_surface_destroy(s->pixels);
    memset(s, 0, sizeof *s);
}

void kk_sheet_draw(const kk_sheet *s, cairo_t *cr, int row, int col, bool left,
                   int x, int y)
{
    kk_sheet_draw_zoom(s, cr, row, col, left, x, y, 1.0);
}

void kk_sheet_draw_zoom(const kk_sheet *s, cairo_t *cr, int row, int col, bool left,
                        double x, double y, double zoom)
{
    if (row < 0 || row >= s->rows || col < 0 || col >= s->cols)
        return;
    cairo_save(cr);
    cairo_translate(cr, x, y);
    if (zoom != 1.0)
        cairo_scale(cr, zoom, zoom);
    if (left) {
        cairo_translate(cr, s->cell_w, 0);
        cairo_scale(cr, -1, 1);
    }
    cairo_scale(cr, (double)s->cell_w / s->store_w,
                (double)s->cell_h / s->store_h);
    cairo_set_source_surface(cr, s->pixels, -col * s->store_w,
                             -row * s->store_h);
    /* Smooth sheets are already at screen size: nearest is an exact copy,
     * unless this one avatar is drawn bigger or smaller. */
    bool presized = s->store_w == s->cell_w && s->store_h == s->cell_h;
    cairo_pattern_set_filter(cairo_get_source(cr), presized && zoom != 1.0
                                                       ? CAIRO_FILTER_GOOD
                                                       : CAIRO_FILTER_NEAREST);
    cairo_rectangle(cr, 0, 0, s->store_w, s->store_h);
    cairo_fill(cr);
    cairo_restore(cr);
}

bool kk_sheet_opaque(const kk_sheet *s, int row, int col, bool left, double x,
                     double y)
{
    if (row < 0 || row >= s->rows || col < 0 || col >= s->cols || x < 0 ||
        y < 0 || x >= s->cell_w || y >= s->cell_h || !s->pixels)
        return false;
    if (left)
        x = s->cell_w - x;
    int px = (int)(x * s->store_w / s->cell_w);
    int py = (int)(y * s->store_h / s->cell_h);
    px = px < s->store_w ? px : s->store_w - 1;
    py = py < s->store_h ? py : s->store_h - 1;
    const unsigned char *data = cairo_image_surface_get_data(s->pixels);
    int stride = cairo_image_surface_get_stride(s->pixels);
    const uint32_t *line = (const uint32_t *)(const void *)(data + (size_t)(row * s->store_h + py) * (size_t)stride);
    return (line[col * s->store_w + px] >> 24) >= 64;
}
