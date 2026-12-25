/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef KK_SPRITE_H
#define KK_SPRITE_H

#include <stdbool.h>
#include <stdint.h>

#include <cairo.h>

/* A spritesheet cropped to the cells in use. Pixel art is kept at its
 * original size and enlarged with nearest filtering when drawn (cheap in
 * pixman, and 4x less memory at scale 2); smooth sheets are pre-scaled once
 * since bilinear filtering per frame would cost real CPU.
 *
 * Two cases of pixel art are pre-scaled too:
 *  - at a fractional scale (1.4x), nearest makes some pixels one wide and
 *    others two: the cells are enlarged by a whole factor with nearest and
 *    then smoothly reduced, so every pixel keeps the same size;
 *  - dithered sheets (pictures that came from low-colour GIFs, like some
 *    pony avatars), whose checkerboards of two colours look like noise when
 *    enlarged: neighbouring pixels of close colours are blended (outlines
 *    and eyes, far in colour, stay sharp) and the sheet is scaled smoothly. */
typedef struct {
    cairo_surface_t *pixels; /* avatars face right in the source */
    int store_w, store_h;    /* cell size inside pixels */
    int cell_w, cell_h;      /* on-screen cell size */
    int cols, rows;
    int foot_pad; /* on-screen transparent rows under the feet in idle/walk */
    int head_pad; /* same, above the head */
    bool dedithered; /* the source was found dithered and blended */
    bool exact;      /* stored pixels are the source's own (not rescaled or
                      * blended), so a palette can be applied to a copy */
} kk_sheet;

/* Exact colour swap applied to the source pixels (a palette). */
typedef struct {
    const uint32_t *from, *to; /* ARGB, not premultiplied */
    int n;
} kk_recolor;

/* Loads png, cut in frame_w x frame_h cells, scaled by scale. smooth picks
 * bilinear filtering instead of nearest (pixel art). Only the first
 * max_rows x max_cols cells are kept (0 = all). recolor may be NULL. */
int kk_sheet_load(kk_sheet *s, const char *png, int frame_w, int frame_h,
                  double scale, bool smooth, int max_rows, int max_cols,
                  const kk_recolor *recolor);
void kk_sheet_free(kk_sheet *s);

/* A copy of an exact sheet with a palette applied, without reading or
 * decoding the PNG again (the slow part of loading). -1 when src is not
 * exact or there is no memory. */
int kk_sheet_recolor_copy(kk_sheet *dst, const kk_sheet *src,
                          const kk_recolor *recolor);

/* Draws cell (row, col) with its top-left corner at (x, y). */
void kk_sheet_draw(const kk_sheet *s, cairo_t *cr, int row, int col, bool left,
                   int x, int y);
/* Same, zoom times bigger (a single avatar made bigger or smaller). */
void kk_sheet_draw_zoom(const kk_sheet *s, cairo_t *cr, int row, int col, bool left,
                        double x, double y, double zoom);

/* Whether the pixel at (x, y) of cell (row, col), in on-screen cell
 * coordinates (cell_w x cell_h, mirrored when left), is not transparent. */
bool kk_sheet_opaque(const kk_sheet *s, int row, int col, bool left, double x,
                     double y);

#endif
