/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "config.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "util.h"

#define CMD_PREFIX "command."
#define SOUND_PREFIX "sound."
#define TIMER_PREFIX "timer."
#define SCENERY_PREFIX "scenery."
#define MAX_NAME 64

static const char *const ACTIONS[] = {
    "avatar", "color", "gear", "jump", "sit", "dance",
    "emote", "hug", "attack", "sound", "help", "text", "image", "nowplaying",
    "points", "give", "award", "top", "left", "right", "move", "stand",
    "freeze", "scale", "sling", "bomb", "spawn", "roll", "8ball", "slots",
    "bet", "question", NULL,
};

/* Cooldowns follow Stream Avatars' defaults where it has one. CMD_AS is a
 * command named differently from its action. */
#define CMD_PRICED(n, act, who, ucd, gcd, price, ...)                          \
    {.name = (char *)n, .action = (char *)act, .aliases = {__VA_ARGS__},     \
     .n_aliases = (int)(sizeof((const char *[]){__VA_ARGS__}) /              \
                        sizeof(const char *)),                               \
     .user_cd = ucd, .global_cd = gcd, .role = who, .enabled = true,         \
     .params = KK_CMD_PARAMS_INIT, .cost = price}
#define CMD_FULL(n, act, who, ucd, gcd, ...) CMD_PRICED(n, act, who, ucd, gcd, 0, __VA_ARGS__)
#define CMD_AS(n, act, ucd, gcd, ...) CMD_FULL(n, act, KK_ROLE_ANYONE, ucd, gcd, __VA_ARGS__)
#define CMD(n, ucd, gcd, ...) CMD_AS(n, n, ucd, gcd, __VA_ARGS__)

static const kk_config_command DEFAULT_COMMANDS[] = {
    CMD("avatar", 5, 0, "personagem", "char"),
    CMD("color", 5, 0, "cor", "colour", "paleta", "palette"),
    CMD("gear", 5, 0, "item", "acessorio", "acessório", "equip"),
    CMD("jump", 3, 0, "pula", "pular"),
    CMD("sit", 10, 0, "senta", "sentar"),
    CMD("dance", 60, 0, "danca", "dança", "dancar", "dançar"),
    CMD("emote", 15, 0, "anim"),
    CMD("hug", 60, 0, "abraco", "abraço", "abracar", "abraçar"),
    CMD("attack", 120, 0, "ataque", "atacar", "bater"),
    CMD("sound", 30, 3, "som", "play", "sfx", "mesa"),
    CMD("help", 10, 2, "ajuda", "comandos", "commands", "ajudar"),
    CMD_AS("song", "nowplaying", 10, 3, "musica", "música", "np", "tocando"),
    CMD("points", 10, 0, "pontos", "saldo", "carteira"),
    CMD("give", 30, 0, "doar", "dar", "presentear"),
    CMD_FULL("award", "award", KK_ROLE_MOD, 0, 0, "premiar", "bonus"),
    CMD("top", 30, 5, "ranking", "rank"),
    CMD("left", 3, 0, "esquerda"),
    CMD("right", 3, 0, "direita"),
    CMD("move", 3, 0, "mover", "andar"),
    CMD("stand", 3, 0, "levantar", "levanta"),
    CMD_FULL("freeze", "freeze", KK_ROLE_MOD, 0, 0, "congelar"),
    CMD_FULL("scale", "scale", KK_ROLE_MOD, 0, 0, "tamanho", "escala"),
    CMD("sling", 30, 0, "estilingue", "lancar", "lançar"),
    CMD_PRICED("bomb", "bomb", KK_ROLE_ANYONE, 30, 0, 10, "bomba"),
    CMD_FULL("spawn", "spawn", KK_ROLE_MOD, 0, 10, "estrelas", "coletaveis", "coletáveis"),
    CMD("roll", 10, 0, "dado", "rolar"),
    CMD_AS("bola8", "8ball", 10, 0, "8ball", "bola"),
    CMD("slots", 30, 0, "cacaniquel", "caçaniquel", "slot"),
    CMD("bet", 4, 0, "aposta", "apostar", "roleta"),
    CMD("question", 30, 0, "pergunta", "pergunte", "duvida", "dúvida"),
};
#undef CMD
#undef CMD_AS
#undef CMD_FULL
#undef CMD_PRICED

const kk_config_command *kk_config_default_commands(int *n)
{
    *n = (int)(sizeof DEFAULT_COMMANDS / sizeof DEFAULT_COMMANDS[0]);
    return DEFAULT_COMMANDS;
}

const char *const *kk_config_actions(void)
{
    return ACTIONS;
}

/* ---- value parsers ------------------------------------------------------- */

bool kk_parse_long(const char *s, long lo, long hi, long *out)
{
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno || end == s || *end || v < lo || v > hi)
        return false;
    *out = v;
    return true;
}

bool kk_parse_double(const char *s, double lo, double hi, double *out)
{
    char *end;
    errno = 0;
    double v = strtod(s, &end);
    if (errno || end == s || *end || !isfinite(v) || v < lo || v > hi)
        return false;
    *out = v;
    return true;
}

bool kk_parse_color(const char *s, uint32_t *out)
{
    if (*s == '#')
        s++;
    size_t n = strlen(s);
    if (n != 6 && n != 3)
        return false;
    uint32_t v = 0;
    for (size_t i = 0; i < n; i++) {
        int d;
        if (s[i] >= '0' && s[i] <= '9')
            d = s[i] - '0';
        else if (s[i] >= 'a' && s[i] <= 'f')
            d = s[i] - 'a' + 10;
        else if (s[i] >= 'A' && s[i] <= 'F')
            d = s[i] - 'A' + 10;
        else
            return false;
        v = n == 6 ? v << 4 | (uint32_t)d : v << 8 | (uint32_t)(d * 17);
    }
    *out = v;
    return true;
}

void kk_format_color(char out[8], uint32_t c)
{
    snprintf(out, 8, "#%06x", (unsigned)(c & 0xffffff));
}

bool kk_parse_rgba(const char *s, uint32_t *out)
{
    const char *h = *s == '#' ? s + 1 : s;
    if (strlen(h) != 8) {
        uint32_t rgb;
        if (!kk_parse_color(s, &rgb))
            return false;
        *out = rgb << 8 | 0xff;
        return true;
    }
    char rgb[7], *end;
    memcpy(rgb, h, 6);
    rgb[6] = '\0';
    uint32_t c;
    if (!kk_parse_color(rgb, &c) || !isxdigit((unsigned char)h[6]) ||
        !isxdigit((unsigned char)h[7]))
        return false;
    unsigned long a = strtoul(h + 6, &end, 16);
    *out = c << 8 | (uint32_t)a;
    return true;
}

void kk_format_rgba(char out[10], uint32_t c)
{
    snprintf(out, 10, "#%08x", (unsigned)c);
}

bool kk_parse_size(const char *s, int *w, int *h)
{
    int a, b;
    char extra;
    if (sscanf(s, "%dx%d%c", &a, &b, &extra) != 2 || a < 1 || b < 1 ||
        a > 16384 || b > 16384)
        return false;
    *w = a;
    *h = b;
    return true;
}

bool kk_parse_bool(const char *s, bool *out)
{
    static const char *const yes[] = {"yes", "true", "on", "1", "sim", NULL};
    static const char *const no[] = {"no", "false", "off", "0", "não", "nao", NULL};
    for (int i = 0; yes[i]; i++)
        if (strcasecmp(s, yes[i]) == 0) {
            *out = true;
            return true;
        }
    for (int i = 0; no[i]; i++)
        if (strcasecmp(s, no[i]) == 0) {
            *out = false;
            return true;
        }
    return false;
}

static const char *const ROLES[KK_ROLE_COUNT] = {"anyone", "member", "trusted",
                                                 "mod", "owner"};

bool kk_parse_role(const char *s, kk_role *out)
{
    for (int i = 0; i < KK_ROLE_COUNT; i++)
        if (strcasecmp(s, ROLES[i]) == 0) {
            *out = (kk_role)i;
            return true;
        }
    return false;
}

const char *kk_role_name(kk_role r)
{
    return r >= KK_ROLE_ANYONE && r < KK_ROLE_COUNT ? ROLES[r] : "anyone";
}

/* ---- life cycle ---------------------------------------------------------- */

bool kk_config_set_str(char **dst, const char *value)
{
    char *v = value ? strdup(value) : NULL;
    if (value && !v)
        return false;
    free(*dst);
    *dst = v;
    return true;
}

static void command_free(kk_config_command *k)
{
    free(k->name);
    free(k->action);
    free(k->data);
    free(k->params.sound);
    for (int i = 0; i < k->n_aliases; i++)
        free(k->aliases[i]);
}

static bool command_copy(kk_config_command *dst, const kk_config_command *src)
{
    *dst = (kk_config_command){
        .n_aliases = src->n_aliases,
        .user_cd = src->user_cd,
        .global_cd = src->global_cd,
        .role = src->role,
        .enabled = src->enabled,
        .params = src->params,
        .cost = src->cost,
    };
    dst->params.sound = NULL; /* params came over shallow; copy the string */
    bool ok = kk_config_set_str(&dst->name, src->name) &&
              kk_config_set_str(&dst->action, src->action) &&
              kk_config_set_str(&dst->data, src->data) &&
              kk_config_set_str(&dst->params.sound, src->params.sound);
    for (int i = 0; i < src->n_aliases; i++)
        ok = kk_config_set_str(&dst->aliases[i], src->aliases[i]) && ok;
    return ok;
}

static void sound_free(kk_config_sound *s)
{
    free(s->name);
    free(s->file);
    for (int i = 0; i < s->n_aliases; i++)
        free(s->aliases[i]);
}

static kk_config_sound *add_sound(kk_config *c)
{
    kk_config_sound *ns = realloc(c->sounds, (size_t)(c->n_sounds + 1) * sizeof *ns);
    if (!ns)
        return NULL;
    c->sounds = ns;
    kk_config_sound *s = &ns[c->n_sounds++];
    memset(s, 0, sizeof *s);
    s->volume = 100;
    s->cost = -1;
    return s;
}

static bool sound_copy(kk_config_sound *dst, const kk_config_sound *src)
{
    *dst = (kk_config_sound){.n_aliases = src->n_aliases, .volume = src->volume,
                             .cost = src->cost};
    bool ok = kk_config_set_str(&dst->name, src->name) &&
              kk_config_set_str(&dst->file, src->file);
    for (int i = 0; i < src->n_aliases; i++)
        ok = kk_config_set_str(&dst->aliases[i], src->aliases[i]) && ok;
    return ok;
}

static void timer_free(kk_config_timer *t)
{
    free(t->name);
    free(t->command);
}

static kk_config_timer *add_timer(kk_config *c, const char *name)
{
    kk_config_timer *nt = realloc(c->timers, (size_t)(c->n_timers + 1) * sizeof *nt);
    if (!nt)
        return NULL;
    c->timers = nt;
    kk_config_timer *t = &nt[c->n_timers];
    *t = (kk_config_timer){.enabled = true};
    if (!kk_config_set_str(&t->name, name))
        return NULL;
    c->n_timers++;
    return t;
}

static void scenery_free(kk_config_scenery *s)
{
    free(s->name);
    free(s->file);
}

static kk_config_scenery *add_scenery(kk_config *c, const char *name)
{
    if (c->n_scenery == KK_CONFIG_MAX_SCENERY)
        return NULL;
    kk_config_scenery *ns = realloc(c->scenery, (size_t)(c->n_scenery + 1) * sizeof *ns);
    if (!ns)
        return NULL;
    c->scenery = ns;
    kk_config_scenery *s = &ns[c->n_scenery];
    *s = (kk_config_scenery){.x = 50, .y = 50, .scale = 100, .enabled = true};
    if (!kk_config_set_str(&s->name, name))
        return NULL;
    c->n_scenery++;
    return s;
}

static kk_config_command *add_command(kk_config *c)
{
    kk_config_command *nc =
        realloc(c->commands, (size_t)(c->n_commands + 1) * sizeof *nc);
    if (!nc)
        return NULL;
    c->commands = nc;
    kk_config_command *k = &nc[c->n_commands++];
    memset(k, 0, sizeof *k);
    return k;
}

void kk_config_free(kk_config *c)
{
    for (int i = 0; i < c->n_show; i++)
        free(c->show[i]);
    free(c->default_avatar);
    free(c->sa_dir);
    free(c->avatar_paths);
    free(c->name_font);
    free(c->bubble_font);
    free(c->youtube);
    free(c->twitch);
    free(c->kick);
    free(c->odysee);
    free(c->users);
    free(c->socket);
    for (int i = 0; i < c->n_commands; i++)
        command_free(&c->commands[i]);
    free(c->commands);
    free(c->sound_device);
    for (int i = 0; i < c->n_sounds; i++)
        sound_free(&c->sounds[i]);
    free(c->sounds);
    free(c->wall_blacklist);
    free(c->danmaku_font);
    free(c->chatwin_font);
    free(c->chatwin_bg_image);
    free(c->chatwin_hide_users);
    free(c->hl_font);
    free(c->polls_file);
    free(c->poll_font);
    free(c->points_name);
    for (int i = 0; i < c->n_timers; i++)
        timer_free(&c->timers[i]);
    free(c->timers);
    for (int i = 0; i < c->n_scenery; i++)
        scenery_free(&c->scenery[i]);
    free(c->scenery);
    memset(c, 0, sizeof *c);
}

void kk_config_defaults(kk_config *c)
{
    *c = (kk_config){
        .width = 1280,
        .height = 720,
        .fps = 30,
        .scale = 2.0,
        .ground = -1,
        .count = -1,
        .max_avatars = 30,
        .despawn = 300.0,
        .extra_emotes = true,
        .help_bubbles = true,
        .help_count = 3,
        .shortcuts = true,
        .shortcut_cd = 5.0,
        .sound_enabled = true,
        .sound_volume = 100,
        .sound_voices = 8,
        .sound_commands = true,
        .show_names = true,
        .name_idle_seconds = 30,
        .show_bubbles = true,
        .bubble_seconds = -1,
        .help_seconds = -1,
        .name_size = 11,
        .bubble_size = 10,
        .wall_enabled = true,
        .wall_duration = 5,
        .wall_size = 48,
        .wall_min_message = 3,
        .wall_combo = 3,
        .wall_combo_window = 10,
        .wall_max_message = 10,
        .wall_max_screen = 150,
        .wall_reactions = true,
        .wall_reactions_per_icon = 1,
        .danmaku_seconds = 8,
        .danmaku_size = 24,
        .danmaku_color = 0xffffff,
        .danmaku_outline = 0x000000,
        .danmaku_paid_color = 0xffd24a,
        .danmaku_member_color = 0x8ef09c,
        .danmaku_opacity = 100,
        .danmaku_avoid = true,
        .danmaku_max = 100,
        .chatwin_width = 400,
        .chatwin_height = 600,
        .chatwin_resizable = true,
        .chatwin_size = 14,
        .chatwin_text_color = 0xffffff,
        .chatwin_name_color = 0xffffff,
        .chatwin_badge_colors = true,
        .chatwin_outline = 0x000000,
        .chatwin_outline_width = 2,
        .chatwin_paid_color = 0xffd24a,
        .chatwin_member_color = 0x8ef09c,
        .chatwin_bg_color = 0x00000080,
        .chatwin_show_platform = true,
        .chatwin_show_photo = true,
        .chatwin_hide_commands = true,
        .chatwin_history = 200,
        .hl_card = true,
        .hl_x = 50,
        .hl_y = 25,
        .hl_width = 50,
        .hl_size = 18,
        .hl_spotlight = true,
        .questions_max = 50,
        .poll_size = 16,
        .poll_results = 15,
        .poll_panel = true,
        .points_enabled = true,
        .points_message = 1,
        .points_message_cd = 30,
        .points_watch = 5,
        .points_watch_minutes = 5,
        .points_arrival = 10,
        .points_paid = 100,
        .points_member = 100,
        .points_catch = 5,
        .points_min_bet = 5,
        .points_max_bet = 5000,
        .roulette_seconds = 20,
    };
    int n;
    const kk_config_command *d = kk_config_default_commands(&n);
    for (int i = 0; i < n; i++) {
        kk_config_command *k = add_command(c);
        if (!k || !command_copy(k, &d[i]))
            return; /* out of memory: fewer commands, nothing worse */
    }
}

bool kk_config_copy(kk_config *dst, const kk_config *src)
{
    *dst = *src;
    dst->avatar_paths = NULL;
    dst->default_avatar = dst->sa_dir = dst->youtube = dst->twitch = dst->kick = dst->odysee =
        dst->users = dst->socket = NULL;
    dst->name_font = dst->bubble_font = NULL;
    dst->commands = NULL;
    dst->n_commands = 0;
    dst->sound_device = NULL;
    dst->sounds = NULL;
    dst->n_sounds = 0;
    dst->wall_blacklist = NULL;
    dst->danmaku_font = NULL;
    dst->chatwin_font = dst->chatwin_bg_image = dst->chatwin_hide_users = NULL;
    dst->hl_font = NULL;
    dst->polls_file = dst->poll_font = NULL;
    dst->points_name = NULL;
    dst->timers = NULL;
    dst->n_timers = 0;
    dst->scenery = NULL;
    dst->n_scenery = 0;
    bool ok = true;
    memset(dst->show, 0, sizeof dst->show);
    for (int i = 0; i < src->n_show; i++)
        ok = kk_config_set_str(&dst->show[i], src->show[i]) && ok;
    ok = kk_config_set_str(&dst->default_avatar, src->default_avatar) && ok;
    ok = kk_config_set_str(&dst->sa_dir, src->sa_dir) && ok;
    ok = kk_config_set_str(&dst->avatar_paths, src->avatar_paths) && ok;
    ok = kk_config_set_str(&dst->name_font, src->name_font) && ok;
    ok = kk_config_set_str(&dst->bubble_font, src->bubble_font) && ok;
    ok = kk_config_set_str(&dst->youtube, src->youtube) && ok;
    ok = kk_config_set_str(&dst->twitch, src->twitch) && ok;
    ok = kk_config_set_str(&dst->kick, src->kick) && ok;
    ok = kk_config_set_str(&dst->odysee, src->odysee) && ok;
    ok = kk_config_set_str(&dst->users, src->users) && ok;
    ok = kk_config_set_str(&dst->socket, src->socket) && ok;
    ok = kk_config_set_str(&dst->wall_blacklist, src->wall_blacklist) && ok;
    ok = kk_config_set_str(&dst->danmaku_font, src->danmaku_font) && ok;
    ok = kk_config_set_str(&dst->chatwin_font, src->chatwin_font) && ok;
    ok = kk_config_set_str(&dst->chatwin_bg_image, src->chatwin_bg_image) && ok;
    ok = kk_config_set_str(&dst->chatwin_hide_users, src->chatwin_hide_users) && ok;
    ok = kk_config_set_str(&dst->hl_font, src->hl_font) && ok;
    ok = kk_config_set_str(&dst->polls_file, src->polls_file) && ok;
    ok = kk_config_set_str(&dst->poll_font, src->poll_font) && ok;
    ok = kk_config_set_str(&dst->points_name, src->points_name) && ok;
    for (int i = 0; i < src->n_timers && ok; i++) {
        kk_config_timer *t = add_timer(dst, src->timers[i].name);
        ok = t && kk_config_set_str(&t->command, src->timers[i].command);
        if (t) {
            t->minutes = src->timers[i].minutes;
            t->messages = src->timers[i].messages;
            t->viewers = src->timers[i].viewers;
            t->enabled = src->timers[i].enabled;
        }
    }
    for (int i = 0; i < src->n_scenery && ok; i++) {
        kk_config_scenery *n = add_scenery(dst, src->scenery[i].name);
        ok = n && kk_config_set_str(&n->file, src->scenery[i].file);
        if (n) {
            n->x = src->scenery[i].x;
            n->y = src->scenery[i].y;
            n->scale = src->scenery[i].scale;
            n->front = src->scenery[i].front;
            n->enabled = src->scenery[i].enabled;
        }
    }
    for (int i = 0; i < src->n_commands && ok; i++) {
        kk_config_command *k = add_command(dst);
        ok = k && command_copy(k, &src->commands[i]);
    }
    ok = ok && kk_config_set_str(&dst->sound_device, src->sound_device);
    for (int i = 0; i < src->n_sounds && ok; i++) {
        kk_config_sound *s = add_sound(dst);
        ok = s && sound_copy(s, &src->sounds[i]);
    }
    return ok;
}

kk_config_command *kk_config_find_command(kk_config *c, const char *name)
{
    for (int i = 0; i < c->n_commands; i++)
        if (strcmp(c->commands[i].name, name) == 0)
            return &c->commands[i];
    return NULL;
}

static bool word_eq(const char *a, const char *b)
{
    if (*a == '!')
        a++;
    return strcasecmp(a, b) == 0;
}

const kk_config_sound *kk_config_find_sound(const kk_config *c, const char *word)
{
    for (int i = 0; i < c->n_sounds; i++) {
        const kk_config_sound *s = &c->sounds[i];
        if (word_eq(word, s->name))
            return s;
        for (int k = 0; k < s->n_aliases; k++)
            if (word_eq(word, s->aliases[k]))
                return s;
    }
    return NULL;
}

static kk_config_sound *find_sound_by_name(kk_config *c, const char *name)
{
    for (int i = 0; i < c->n_sounds; i++)
        if (strcmp(c->sounds[i].name, name) == 0)
            return &c->sounds[i];
    return NULL;
}

bool kk_config_sound_name(char *out, size_t size, const char *file)
{
    const char *base = strrchr(file, '/');
    base = base ? base + 1 : file;
    const char *dot = strrchr(base, '.');
    size_t n = dot && dot != base ? (size_t)(dot - base) : strlen(base);
    size_t o = 0;
    for (size_t i = 0; i < n && o + 1 < size && o + 1 < MAX_NAME; i++) {
        unsigned char ch = (unsigned char)base[i];
        if (isspace(ch) || ch == '!' || ch == ',' || ch == '[' || ch == ']' || ch == '=')
            ch = '_';
        out[o++] = (char)tolower(ch);
    }
    out[o] = '\0';
    return o > 0;
}

static void remove_command(kk_config *c, int i)
{
    command_free(&c->commands[i]);
    memmove(&c->commands[i], &c->commands[i + 1],
            (size_t)(c->n_commands - i - 1) * sizeof *c->commands);
    c->n_commands--;
}

/* ---- lists --------------------------------------------------------------- */

/* Calls fn for each trimmed, non-empty item of a comma-separated list. */
static bool each_item(const char *list, bool (*fn)(void *ud, const char *item),
                      void *ud)
{
    while (*list) {
        size_t n = strcspn(list, ",");
        const char *s = list;
        size_t len = n;
        while (len && isspace((unsigned char)*s)) {
            s++;
            len--;
        }
        while (len && isspace((unsigned char)s[len - 1]))
            len--;
        if (len) {
            char item[256];
            if (len >= sizeof item)
                return false;
            memcpy(item, s, len);
            item[len] = '\0';
            if (!fn(ud, item))
                return false;
        }
        list += n;
        if (*list == ',')
            list++;
    }
    return true;
}

static bool add_show(void *ud, const char *item)
{
    kk_config *c = ud;
    if (c->n_show == KK_CONFIG_MAX_SHOW)
        return false;
    c->show[c->n_show] = NULL;
    if (!kk_config_set_str(&c->show[c->n_show], item))
        return false;
    c->n_show++;
    return true;
}

bool kk_config_set_show(kk_config *c, const char *list)
{
    for (int i = 0; i < c->n_show; i++) {
        free(c->show[i]);
        c->show[i] = NULL;
    }
    c->n_show = 0;
    return each_item(list, add_show, c);
}

static bool is_target_sep(char c)
{
    return c == ',' || isspace((unsigned char)c);
}

bool kk_config_next_target(const char **p, char *out, size_t size)
{
    const char *s = *p;
    for (;;) {
        while (*s && is_target_sep(*s))
            s++;
        if (!*s) {
            *p = s;
            return false;
        }
        size_t n = 0;
        while (s[n] && !is_target_sep(s[n]))
            n++;
        const char *item = s;
        s += n;
        if (n < size) {
            memcpy(out, item, n);
            out[n] = '\0';
            *p = s;
            return true;
        }
    }
}

bool kk_config_append(char **list, const char *item)
{
    if (!*list || !(*list)[0])
        return kk_config_set_str(list, item);
    size_t a = strlen(*list), b = strlen(item);
    char *s = malloc(a + 2 + b + 1);
    if (!s)
        return false;
    memcpy(s, *list, a);
    memcpy(s + a, ", ", 2);
    memcpy(s + a + 2, item, b + 1);
    free(*list);
    *list = s;
    return true;
}

/* Command words: lowercase ASCII, no "!", no spaces. */
static bool normalize_word(char *out, size_t size, const char *in)
{
    if (*in == '!')
        in++;
    size_t n = strlen(in);
    if (n == 0 || n >= size || n >= MAX_NAME)
        return false;
    for (size_t i = 0; i < n; i++) {
        if (isspace((unsigned char)in[i]) || in[i] == '!')
            return false;
        out[i] = (char)tolower((unsigned char)in[i]);
    }
    out[n] = '\0';
    return true;
}

static bool add_alias(void *ud, const char *item)
{
    kk_config_command *k = ud;
    char word[MAX_NAME];
    if (k->n_aliases == KK_CONFIG_MAX_ALIASES || !normalize_word(word, sizeof word, item))
        return false;
    k->aliases[k->n_aliases] = NULL;
    if (!kk_config_set_str(&k->aliases[k->n_aliases], word))
        return false;
    k->n_aliases++;
    return true;
}

static bool set_aliases(kk_config_command *k, const char *list)
{
    for (int i = 0; i < k->n_aliases; i++)
        free(k->aliases[i]);
    k->n_aliases = 0;
    return each_item(list, add_alias, k);
}

static bool add_sound_alias(void *ud, const char *item)
{
    kk_config_sound *s = ud;
    char word[MAX_NAME];
    if (s->n_aliases == KK_CONFIG_MAX_ALIASES || !normalize_word(word, sizeof word, item))
        return false;
    s->aliases[s->n_aliases] = NULL;
    if (!kk_config_set_str(&s->aliases[s->n_aliases], word))
        return false;
    s->n_aliases++;
    return true;
}

static bool set_sound_aliases(kk_config_sound *s, const char *list)
{
    for (int i = 0; i < s->n_aliases; i++)
        free(s->aliases[i]);
    s->n_aliases = 0;
    return each_item(list, add_sound_alias, s);
}

/* ---- applying a file ----------------------------------------------------- */

typedef struct {
    kk_config_warn_fn fn;
    void *ud;
    int line;
    const char *section, *key, *value;
} warner;

static void warnf(const warner *w, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

static void warnf(const warner *w, const char *fmt, ...)
{
    if (!w->fn)
        return;
    char msg[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    w->fn(w->ud, w->line, msg);
}

static void bad_value(const warner *w, const char *expected)
{
    warnf(w, "[%s] %s: valor inválido \"%s\" (%s)", w->section, w->key,
          w->value, expected);
}

static void unknown_key(const warner *w)
{
    warnf(w, "[%s] chave desconhecida: %s", w->section, w->key);
}

static bool key_is(const warner *w, const char *key)
{
    return strcasecmp(w->key, key) == 0;
}

static void get_int(const warner *w, int *dst, long lo, long hi,
                    bool auto_ok)
{
    long v;
    if (auto_ok && strcasecmp(w->value, "auto") == 0)
        *dst = -1;
    else if (kk_parse_long(w->value, lo, hi, &v))
        *dst = (int)v;
    else
        bad_value(w, auto_ok ? "\"auto\" ou um número inteiro"
                             : "um número inteiro");
}

static void get_double(const warner *w, double *dst, double lo, double hi)
{
    if (!kk_parse_double(w->value, lo, hi, dst))
        bad_value(w, "um número");
}

/* "auto" (stored as -1) or seconds. */
static void get_auto_seconds(const warner *w, double *dst)
{
    if (strcasecmp(w->value, "auto") == 0)
        *dst = -1;
    else if (!kk_parse_double(w->value, 0.5, 600, dst))
        bad_value(w, "\"auto\" ou segundos (de 0,5 a 600)");
}

/* A number of points: 0 to a billion. */
static void get_points(const warner *w, long *dst)
{
    long v;
    if (kk_parse_long(w->value, 0, 1000000000L, &v))
        *dst = v;
    else
        bad_value(w, "um número de pontos, de 0 a 1000000000");
}

static void get_bool(const warner *w, bool *dst)
{
    if (!kk_parse_bool(w->value, dst))
        bad_value(w, "yes ou no");
}

/* Empty means "unset" for optional strings. */
static void get_str(const warner *w, char **dst)
{
    kk_config_set_str(dst, w->value[0] ? w->value : NULL);
}

/* Like get_str, with "~/" meaning the home folder. */
static void get_path(const warner *w, char **dst)
{
    const char *home = getenv("HOME");
    char path[KK_PATH_MAX];
    if (strncmp(w->value, "~/", 2) != 0 || !home) {
        get_str(w, dst);
    } else if (!kk_pathf(path, sizeof path, "%s%s", home, w->value + 1)) {
        bad_value(w, "caminho comprido demais");
    } else {
        kk_config_set_str(dst, path);
    }
}

static void apply_window(kk_config *c, const warner *w)
{
    if (key_is(w, "mode")) {
        if (strcasecmp(w->value, "obs") == 0)
            c->desktop = false;
        else if (strcasecmp(w->value, "desktop") == 0)
            c->desktop = true;
        else
            bad_value(w, "obs ou desktop");
    } else if (key_is(w, "size")) {
        if (!kk_parse_size(w->value, &c->width, &c->height))
            bad_value(w, "LxA, ex.: 1920x1080");
    } else if (key_is(w, "fps")) {
        get_int(w, &c->fps, 1, 240, false);
    } else {
        unknown_key(w);
    }
}

static void apply_avatars(kk_config *c, const warner *w)
{
    if (key_is(w, "scale"))
        get_double(w, &c->scale, 0.1, 16.0);
    else if (key_is(w, "ground"))
        get_int(w, &c->ground, 0, 16384, true);
    else if (key_is(w, "count"))
        get_int(w, &c->count, 0, 1000, true);
    else if (key_is(w, "show")) {
        if (!kk_config_set_show(c, w->value))
            bad_value(w, "nomes separados por vírgula");
    } else if (key_is(w, "default"))
        get_str(w, &c->default_avatar);
    else if (key_is(w, "sa_dir")) {
        if (strcasecmp(w->value, "off") == 0 || strcasecmp(w->value, "no") == 0)
            kk_config_set_str(&c->sa_dir, "");
        else
            get_path(w, &c->sa_dir);
    } else if (key_is(w, "paths"))
        get_str(w, &c->avatar_paths);
    else if (key_is(w, "show_names"))
        get_bool(w, &c->show_names);
    else if (key_is(w, "name_idle_hide"))
        get_bool(w, &c->name_idle_hide);
    else if (key_is(w, "name_idle_seconds"))
        get_int(w, &c->name_idle_seconds, 1, 86400, false);
    else if (key_is(w, "name_position")) {
        if (strcasecmp(w->value, "below") == 0)
            c->name_above = false;
        else if (strcasecmp(w->value, "above") == 0)
            c->name_above = true;
        else
            bad_value(w, "below ou above");
    } else if (key_is(w, "show_bubbles"))
        get_bool(w, &c->show_bubbles);
    else if (key_is(w, "bubble_seconds"))
        get_auto_seconds(w, &c->bubble_seconds);
    else if (key_is(w, "name_font"))
        get_str(w, &c->name_font);
    else if (key_is(w, "name_size"))
        get_double(w, &c->name_size, 4, 200);
    else if (key_is(w, "bubble_font"))
        get_str(w, &c->bubble_font);
    else if (key_is(w, "bubble_size"))
        get_double(w, &c->bubble_size, 4, 200);
    else
        unknown_key(w);
}

static void apply_chat(kk_config *c, const warner *w)
{
    int v;
    if (key_is(w, "youtube"))
        get_str(w, &c->youtube);
    else if (key_is(w, "twitch"))
        get_str(w, &c->twitch);
    else if (key_is(w, "kick"))
        get_str(w, &c->kick);
    else if (key_is(w, "odysee"))
        get_str(w, &c->odysee);
    else if (key_is(w, "third_party_emotes"))
        get_bool(w, &c->extra_emotes);
    else if (key_is(w, "demo"))
        get_bool(w, &c->demo);
    else if (key_is(w, "max"))
        get_int(w, &c->max_avatars, 1, 1000, false);
    else if (key_is(w, "despawn")) {
        v = (int)c->despawn;
        get_int(w, &v, 5, 86400, false);
        c->despawn = v;
    } else if (key_is(w, "verbose"))
        get_bool(w, &c->verbose);
    else if (key_is(w, "users"))
        get_path(w, &c->users);
    else
        unknown_key(w);
}

static void apply_control(kk_config *c, const warner *w)
{
    if (!key_is(w, "socket"))
        unknown_key(w);
    else if (strcasecmp(w->value, "off") == 0 || strcasecmp(w->value, "no") == 0)
        kk_config_set_str(&c->socket, "");
    else
        get_path(w, &c->socket);
}

static void apply_commands(kk_config *c, const warner *w)
{
    if (key_is(w, "shortcuts"))
        get_bool(w, &c->shortcuts);
    else if (key_is(w, "shortcut_cooldown"))
        get_double(w, &c->shortcut_cd, 0, 86400);
    else if (key_is(w, "shortcut_cost"))
        get_points(w, &c->shortcut_cost);
    else if (key_is(w, "help_bubbles"))
        get_bool(w, &c->help_bubbles);
    else if (key_is(w, "help_count"))
        get_int(w, &c->help_count, 1, 20, false);
    else if (key_is(w, "help_seconds"))
        get_auto_seconds(w, &c->help_seconds);
    else
        unknown_key(w);
}

static void apply_soundboard(kk_config *c, const warner *w)
{
    if (key_is(w, "enabled"))
        get_bool(w, &c->sound_enabled);
    else if (key_is(w, "volume"))
        get_int(w, &c->sound_volume, 0, 400, false);
    else if (key_is(w, "device"))
        get_str(w, &c->sound_device);
    else if (key_is(w, "voices"))
        get_int(w, &c->sound_voices, 1, 64, false);
    else if (key_is(w, "commands"))
        get_bool(w, &c->sound_commands);
    else
        unknown_key(w);
}

static void apply_wall(kk_config *c, const warner *w)
{
    if (key_is(w, "enabled"))
        get_bool(w, &c->wall_enabled);
    else if (key_is(w, "duration"))
        get_double(w, &c->wall_duration, 0.5, 60);
    else if (key_is(w, "size"))
        get_int(w, &c->wall_size, 8, 512, false);
    else if (key_is(w, "style")) {
        if (strcasecmp(w->value, "rise") == 0)
            c->wall_style = KK_CONFIG_WALL_RISE;
        else if (strcasecmp(w->value, "bounce") == 0)
            c->wall_style = KK_CONFIG_WALL_BOUNCE;
        else if (strcasecmp(w->value, "fly") == 0)
            c->wall_style = KK_CONFIG_WALL_FLY;
        else
            bad_value(w, "rise, bounce ou fly");
    } else if (key_is(w, "min_per_message"))
        get_int(w, &c->wall_min_message, 0, 64, false);
    else if (key_is(w, "combo_count"))
        get_int(w, &c->wall_combo, 0, 50, false);
    else if (key_is(w, "combo_window"))
        get_double(w, &c->wall_combo_window, 1, 600);
    else if (key_is(w, "max_per_message"))
        get_int(w, &c->wall_max_message, 1, 64, false);
    else if (key_is(w, "max_on_screen"))
        get_int(w, &c->wall_max_screen, 1, 1000, false);
    else if (key_is(w, "reactions"))
        get_bool(w, &c->wall_reactions);
    else if (key_is(w, "reactions_per_icon"))
        get_int(w, &c->wall_reactions_per_icon, 1, 1000, false);
    else if (key_is(w, "blacklist"))
        get_str(w, &c->wall_blacklist);
    else
        unknown_key(w);
}

static void get_color(const warner *w, uint32_t *dst)
{
    if (!kk_parse_color(w->value, dst))
        bad_value(w, "uma cor como #ffcc00");
}

static void apply_danmaku(kk_config *c, const warner *w)
{
    if (key_is(w, "enabled"))
        get_bool(w, &c->danmaku_enabled);
    else if (key_is(w, "seconds"))
        get_double(w, &c->danmaku_seconds, 1, 60);
    else if (key_is(w, "font"))
        get_str(w, &c->danmaku_font);
    else if (key_is(w, "size"))
        get_double(w, &c->danmaku_size, 4, 200);
    else if (key_is(w, "color"))
        get_color(w, &c->danmaku_color);
    else if (key_is(w, "outline"))
        get_color(w, &c->danmaku_outline);
    else if (key_is(w, "paid_color"))
        get_color(w, &c->danmaku_paid_color);
    else if (key_is(w, "member_color"))
        get_color(w, &c->danmaku_member_color);
    else if (key_is(w, "opacity"))
        get_int(w, &c->danmaku_opacity, 10, 100, false);
    else if (key_is(w, "avoid_avatars"))
        get_bool(w, &c->danmaku_avoid);
    else if (key_is(w, "max_on_screen"))
        get_int(w, &c->danmaku_max, 1, 1000, false);
    else
        unknown_key(w);
}

static void get_choice(const warner *w, bool *dst, const char *no, const char *yes)
{
    if (strcasecmp(w->value, no) == 0)
        *dst = false;
    else if (strcasecmp(w->value, yes) == 0)
        *dst = true;
    else {
        char expected[64];
        snprintf(expected, sizeof expected, "%s ou %s", no, yes);
        bad_value(w, expected);
    }
}

static void apply_chat_window(kk_config *c, const warner *w)
{
    if (key_is(w, "open"))
        get_bool(w, &c->chatwin_open);
    else if (key_is(w, "size")) {
        if (!kk_parse_size(w->value, &c->chatwin_width, &c->chatwin_height))
            bad_value(w, "LxA, ex.: 400x600");
    } else if (key_is(w, "resizable"))
        get_bool(w, &c->chatwin_resizable);
    else if (key_is(w, "above"))
        get_bool(w, &c->chatwin_above);
    else if (key_is(w, "style"))
        get_choice(w, &c->chatwin_bubbles, "own", "bubbles");
    else if (key_is(w, "font"))
        get_str(w, &c->chatwin_font);
    else if (key_is(w, "font_size"))
        get_double(w, &c->chatwin_size, 4, 200);
    else if (key_is(w, "text_color"))
        get_color(w, &c->chatwin_text_color);
    else if (key_is(w, "name_color"))
        get_color(w, &c->chatwin_name_color);
    else if (key_is(w, "badge_colors"))
        get_bool(w, &c->chatwin_badge_colors);
    else if (key_is(w, "outline"))
        get_color(w, &c->chatwin_outline);
    else if (key_is(w, "outline_width"))
        get_int(w, &c->chatwin_outline_width, 0, 20, false);
    else if (key_is(w, "paid_color"))
        get_color(w, &c->chatwin_paid_color);
    else if (key_is(w, "member_color"))
        get_color(w, &c->chatwin_member_color);
    else if (key_is(w, "background")) {
        if (strcasecmp(w->value, "transparent") == 0)
            c->chatwin_background = KK_CONFIG_BG_TRANSPARENT;
        else if (strcasecmp(w->value, "color") == 0)
            c->chatwin_background = KK_CONFIG_BG_COLOR;
        else if (strcasecmp(w->value, "image") == 0)
            c->chatwin_background = KK_CONFIG_BG_IMAGE;
        else
            bad_value(w, "transparent, color ou image");
    } else if (key_is(w, "background_color")) {
        if (!kk_parse_rgba(w->value, &c->chatwin_bg_color))
            bad_value(w, "uma cor como #000000 ou, com transparência, #00000080");
    } else if (key_is(w, "background_image"))
        get_path(w, &c->chatwin_bg_image);
    else if (key_is(w, "background_mode"))
        get_choice(w, &c->chatwin_bg_tile, "stretch", "tile");
    else if (key_is(w, "show_platform"))
        get_bool(w, &c->chatwin_show_platform);
    else if (key_is(w, "show_photo"))
        get_bool(w, &c->chatwin_show_photo);
    else if (key_is(w, "show_time"))
        get_bool(w, &c->chatwin_show_time);
    else if (key_is(w, "hide_commands"))
        get_bool(w, &c->chatwin_hide_commands);
    else if (key_is(w, "hide_users"))
        get_str(w, &c->chatwin_hide_users);
    else if (key_is(w, "fade"))
        get_double(w, &c->chatwin_fade, 0, 3600);
    else if (key_is(w, "newest"))
        get_choice(w, &c->chatwin_newest_top, "bottom", "top");
    else if (key_is(w, "history"))
        get_int(w, &c->chatwin_history, 10, 5000, false);
    else
        unknown_key(w);
}

static void apply_highlight(kk_config *c, const warner *w)
{
    if (key_is(w, "card"))
        get_bool(w, &c->hl_card);
    else if (key_is(w, "x"))
        get_double(w, &c->hl_x, 0, 100);
    else if (key_is(w, "y"))
        get_double(w, &c->hl_y, 0, 100);
    else if (key_is(w, "width"))
        get_double(w, &c->hl_width, 10, 100);
    else if (key_is(w, "font"))
        get_str(w, &c->hl_font);
    else if (key_is(w, "font_size"))
        get_double(w, &c->hl_size, 4, 200);
    else if (key_is(w, "seconds"))
        get_double(w, &c->hl_seconds, 0, 3600);
    else if (key_is(w, "spotlight"))
        get_bool(w, &c->hl_spotlight);
    else
        unknown_key(w);
}

static void apply_questions(kk_config *c, const warner *w)
{
    if (key_is(w, "auto"))
        get_bool(w, &c->questions_auto);
    else if (key_is(w, "max"))
        get_int(w, &c->questions_max, 1, 1000, false);
    else
        unknown_key(w);
}

static void apply_polls(kk_config *c, const warner *w)
{
    if (key_is(w, "file"))
        get_path(w, &c->polls_file);
    else if (key_is(w, "font"))
        get_str(w, &c->poll_font);
    else if (key_is(w, "font_size"))
        get_double(w, &c->poll_size, 4, 200);
    else if (key_is(w, "results_seconds"))
        get_double(w, &c->poll_results, 0, 3600);
    else if (key_is(w, "panel"))
        get_bool(w, &c->poll_panel);
    else if (key_is(w, "y"))
        get_double(w, &c->poll_y, 0, 90);
    else if (key_is(w, "align")) {
        if (strcasecmp(w->value, "center") == 0)
            c->poll_align = KK_CONFIG_ALIGN_CENTER;
        else if (strcasecmp(w->value, "left") == 0)
            c->poll_align = KK_CONFIG_ALIGN_LEFT;
        else if (strcasecmp(w->value, "right") == 0)
            c->poll_align = KK_CONFIG_ALIGN_RIGHT;
        else
            bad_value(w, "center, left ou right");
    }
    else
        unknown_key(w);
}

static void apply_sound(kk_config *c, const warner *w, const char *name)
{
    kk_config_sound *s = find_sound_by_name(c, name);
    if (!s && (!(s = add_sound(c)) || !kk_config_set_str(&s->name, name)))
        return;
    if (key_is(w, "file"))
        get_path(w, &s->file);
    else if (key_is(w, "aliases")) {
        if (!set_sound_aliases(s, w->value))
            bad_value(w, "até 8 palavras separadas por vírgula");
    } else if (key_is(w, "volume"))
        get_int(w, &s->volume, 0, 400, false);
    else if (key_is(w, "cost"))
        get_points(w, &s->cost);
    else
        unknown_key(w);
}

static void apply_timer(kk_config *c, const warner *w, const char *name)
{
    kk_config_timer *t = NULL;
    for (int i = 0; i < c->n_timers && !t; i++)
        if (strcmp(c->timers[i].name, name) == 0)
            t = &c->timers[i];
    if (!t && !(t = add_timer(c, name)))
        return;
    if (key_is(w, "command"))
        get_str(w, &t->command);
    else if (key_is(w, "minutes"))
        get_double(w, &t->minutes, 0, 1440);
    else if (key_is(w, "messages"))
        get_int(w, &t->messages, 0, 100000, false);
    else if (key_is(w, "viewers"))
        get_int(w, &t->viewers, 0, 1000, false);
    else if (key_is(w, "enabled"))
        get_bool(w, &t->enabled);
    else
        unknown_key(w);
}

static void apply_scenery(kk_config *c, const warner *w, const char *name)
{
    kk_config_scenery *s = NULL;
    for (int i = 0; i < c->n_scenery && !s; i++)
        if (strcmp(c->scenery[i].name, name) == 0)
            s = &c->scenery[i];
    if (!s && !(s = add_scenery(c, name))) {
        warnf(w, "[" SCENERY_PREFIX "%s]: no máximo %d imagens fixas; ignorada",
              name, KK_CONFIG_MAX_SCENERY);
        return;
    }
    if (key_is(w, "file"))
        get_path(w, &s->file);
    else if (key_is(w, "x"))
        get_double(w, &s->x, -100, 200);
    else if (key_is(w, "y"))
        get_double(w, &s->y, -100, 200);
    else if (key_is(w, "scale"))
        get_double(w, &s->scale, 1, 2000);
    else if (key_is(w, "layer")) {
        if (strcasecmp(w->value, "front") == 0)
            s->front = true;
        else if (strcasecmp(w->value, "behind") == 0)
            s->front = false;
        else
            bad_value(w, "behind ou front");
    } else if (key_is(w, "enabled"))
        get_bool(w, &s->enabled);
    else
        unknown_key(w);
}

static void apply_points(kk_config *c, const warner *w)
{
    if (key_is(w, "enabled"))
        get_bool(w, &c->points_enabled);
    else if (key_is(w, "name"))
        get_str(w, &c->points_name);
    else if (key_is(w, "start"))
        get_points(w, &c->points_start);
    else if (key_is(w, "message"))
        get_points(w, &c->points_message);
    else if (key_is(w, "message_cooldown"))
        get_double(w, &c->points_message_cd, 0, 86400);
    else if (key_is(w, "watch"))
        get_points(w, &c->points_watch);
    else if (key_is(w, "watch_minutes"))
        get_double(w, &c->points_watch_minutes, 0.5, 1440);
    else if (key_is(w, "arrival"))
        get_points(w, &c->points_arrival);
    else if (key_is(w, "paid"))
        get_points(w, &c->points_paid);
    else if (key_is(w, "member"))
        get_points(w, &c->points_member);
    else if (key_is(w, "catch"))
        get_points(w, &c->points_catch);
    else if (key_is(w, "min_bet"))
        get_points(w, &c->points_min_bet);
    else if (key_is(w, "max_bet"))
        get_points(w, &c->points_max_bet);
    else if (key_is(w, "roulette_seconds"))
        get_double(w, &c->roulette_seconds, 5, 600);
    else
        unknown_key(w);
}

static bool is_action(const char *s)
{
    for (int i = 0; ACTIONS[i]; i++)
        if (strcmp(ACTIONS[i], s) == 0)
            return true;
    return false;
}

static void apply_command(kk_config *c, const warner *w, const char *name)
{
    kk_config_command *k = kk_config_find_command(c, name);
    if (!k) {
        if (!(k = add_command(c)) || !kk_config_set_str(&k->name, name))
            return;
        k->enabled = true;
        k->params = KK_CMD_PARAMS_DEFAULT;
    }
    if (key_is(w, "action")) {
        char a[MAX_NAME];
        if (normalize_word(a, sizeof a, w->value) && is_action(a)) {
            kk_config_set_str(&k->action, a);
        } else {
            char list[256] = "";
            size_t n = 0;
            for (int i = 0; ACTIONS[i] && n < sizeof list; i++)
                n += (size_t)snprintf(list + n, sizeof list - n, "%s%s",
                                      i == 0 ? "" : ACTIONS[i + 1] ? ", " : " ou ", ACTIONS[i]);
            bad_value(w, list);
        }
    } else if (key_is(w, "data")) {
        get_str(w, &k->data);
    } else if (key_is(w, "aliases")) {
        if (!set_aliases(k, w->value))
            bad_value(w, "até 8 palavras separadas por vírgula");
    } else if (key_is(w, "cooldown")) {
        get_double(w, &k->user_cd, 0, 86400);
    } else if (key_is(w, "global_cooldown")) {
        get_double(w, &k->global_cd, 0, 86400);
    } else if (key_is(w, "role")) {
        if (!kk_parse_role(w->value, &k->role))
            bad_value(w, "anyone, member, trusted, mod ou owner");
    } else if (key_is(w, "enabled")) {
        get_bool(w, &k->enabled);
    } else if (key_is(w, "seconds")) {
        get_auto_seconds(w, &k->params.seconds);
    } else if (key_is(w, "x")) {
        get_double(w, &k->params.x, -100, 200);
    } else if (key_is(w, "y")) {
        get_double(w, &k->params.y, -100, 200);
    } else if (key_is(w, "scale")) {
        get_double(w, &k->params.scale, 1, 10000);
    } else if (key_is(w, "sound")) {
        get_str(w, &k->params.sound);
    } else if (key_is(w, "cost")) {
        get_points(w, &k->cost);
    } else {
        unknown_key(w);
    }
}

void kk_config_apply(kk_config *c, const kk_ini *ini, kk_config_warn_fn warn,
                     void *ud)
{
    warner w = {.fn = warn, .ud = ud};
    int it = 0;
    while (kk_ini_next(ini, &it, &w.section, &w.key, &w.value, &w.line)) {
        const char *s = w.section;
        if (strcasecmp(s, "window") == 0) {
            apply_window(c, &w);
        } else if (strcasecmp(s, "avatars") == 0) {
            apply_avatars(c, &w);
        } else if (strcasecmp(s, "chat") == 0) {
            apply_chat(c, &w);
        } else if (strcasecmp(s, "control") == 0) {
            apply_control(c, &w);
        } else if (strcasecmp(s, "commands") == 0) {
            apply_commands(c, &w);
        } else if (strcasecmp(s, "soundboard") == 0) {
            apply_soundboard(c, &w);
        } else if (strcasecmp(s, "emote_wall") == 0) {
            apply_wall(c, &w);
        } else if (strcasecmp(s, "danmaku") == 0) {
            apply_danmaku(c, &w);
        } else if (strcasecmp(s, "chat_window") == 0) {
            apply_chat_window(c, &w);
        } else if (strcasecmp(s, "highlight") == 0) {
            apply_highlight(c, &w);
        } else if (strcasecmp(s, "questions") == 0) {
            apply_questions(c, &w);
        } else if (strcasecmp(s, "polls") == 0) {
            apply_polls(c, &w);
        } else if (strcasecmp(s, "points") == 0) {
            apply_points(c, &w);
        } else if (strncasecmp(s, SOUND_PREFIX, strlen(SOUND_PREFIX)) == 0) {
            char name[MAX_NAME];
            if (normalize_word(name, sizeof name, s + strlen(SOUND_PREFIX)))
                apply_sound(c, &w, name);
            else
                warnf(&w, "[%s]: nome de som inválido", s);
        } else if (strncasecmp(s, TIMER_PREFIX, strlen(TIMER_PREFIX)) == 0) {
            char name[MAX_NAME];
            if (normalize_word(name, sizeof name, s + strlen(TIMER_PREFIX)))
                apply_timer(c, &w, name);
            else
                warnf(&w, "[%s]: nome de timer inválido", s);
        } else if (strncasecmp(s, SCENERY_PREFIX, strlen(SCENERY_PREFIX)) == 0) {
            char name[MAX_NAME];
            if (normalize_word(name, sizeof name, s + strlen(SCENERY_PREFIX)))
                apply_scenery(c, &w, name);
            else
                warnf(&w, "[%s]: nome de imagem inválido", s);
        } else if (strncasecmp(s, CMD_PREFIX, strlen(CMD_PREFIX)) == 0) {
            char name[MAX_NAME];
            if (normalize_word(name, sizeof name, s + strlen(CMD_PREFIX)))
                apply_command(c, &w, name);
            else
                warnf(&w, "[%s]: nome de comando inválido", s);
        } else if (!s[0]) {
            warnf(&w, "%s fora de uma seção", w.key);
        } else {
            warnf(&w, "[%s]: seção desconhecida", s);
        }
    }

    /* New commands need an action. */
    for (int i = c->n_commands - 1; i >= 0; i--)
        if (!c->commands[i].action) {
            char section[MAX_NAME + sizeof CMD_PREFIX];
            snprintf(section, sizeof section, CMD_PREFIX "%s", c->commands[i].name);
            w.line = 0;
            int it2 = 0;
            const char *sec, *key, *val;
            int line;
            while (kk_ini_next(ini, &it2, &sec, &key, &val, &line))
                if (strcasecmp(sec, section) == 0) {
                    w.line = line;
                    break;
                }
            warnf(&w, "[%s]: comando novo sem \"action\"; ignorado", section);
            remove_command(c, i);
        }
    /* A timer needs something to run, and a reason not to run every second. */
    for (int i = c->n_timers - 1; i >= 0; i--) {
        kk_config_timer *t = &c->timers[i];
        const char *why = !t->command                          ? "sem \"command\""
                          : t->minutes <= 0 && t->messages <= 0 ? "sem \"minutes\" nem \"messages\""
                                                                : NULL;
        if (!why)
            continue;
        w.line = 0;
        warnf(&w, "[" TIMER_PREFIX "%s]: %s; ignorado", t->name, why);
        timer_free(t);
        memmove(t, t + 1, (size_t)(c->n_timers - i - 1) * sizeof *t);
        c->n_timers--;
    }
    for (int i = c->n_scenery - 1; i >= 0; i--)
        if (!c->scenery[i].file) {
            w.line = 0;
            warnf(&w, "[" SCENERY_PREFIX "%s]: sem \"file\"; ignorada", c->scenery[i].name);
            scenery_free(&c->scenery[i]);
            memmove(&c->scenery[i], &c->scenery[i + 1],
                    (size_t)(c->n_scenery - i - 1) * sizeof c->scenery[0]);
            c->n_scenery--;
        }
    for (int i = c->n_sounds - 1; i >= 0; i--)
        if (!c->sounds[i].file) {
            w.line = 0;
            warnf(&w, "[" SOUND_PREFIX "%s]: som sem \"file\"; ignorado", c->sounds[i].name);
            sound_free(&c->sounds[i]);
            memmove(&c->sounds[i], &c->sounds[i + 1],
                    (size_t)(c->n_sounds - i - 1) * sizeof *c->sounds);
            c->n_sounds--;
        }
}

static void warn_line(void *ud, int line, const char *msg)
{
    const warner *w = ud;
    if (w->fn)
        w->fn(w->ud, line, msg);
}

int kk_config_load(kk_config *c, const char *path, bool *found,
                   kk_config_warn_fn warn, void *ud)
{
    *found = false;
    char *text = kk_read_file_or_backup(path, kk_ini_text_usable, NULL);
    if (!text)
        return errno == ENOENT ? 0 : -1;
    *found = true;
    warner w = {.fn = warn, .ud = ud};
    kk_ini *ini = kk_ini_parse(text, warn_line, &w);
    free(text);
    if (!ini)
        return -1;
    kk_config_apply(c, ini, warn, ud);
    kk_ini_free(ini);

    /* Sound files may be given relative to the config file. */
    const char *slash = strrchr(path, '/');
    for (int i = 0; slash && i < c->n_sounds; i++) {
        char full[KK_PATH_MAX];
        if (c->sounds[i].file[0] != '/' &&
            kk_pathf(full, sizeof full, "%.*s/%s", (int)(slash - path), path,
                     c->sounds[i].file))
            kk_config_set_str(&c->sounds[i].file, full);
    }
    /* Pictures too, and "~/" is home, as in path keys. */
    const char *home = getenv("HOME");
    for (int i = 0; i < c->n_commands; i++) {
        kk_config_command *k = &c->commands[i];
        char full[KK_PATH_MAX];
        if (!k->action || strcmp(k->action, "image") != 0 || !k->data || k->data[0] == '/')
            continue;
        if (strncmp(k->data, "~/", 2) == 0 ? home && kk_pathf(full, sizeof full, "%s%s", home,
                                                              k->data + 1)
                                           : slash && kk_pathf(full, sizeof full, "%.*s/%s",
                                                               (int)(slash - path), path,
                                                               k->data))
            kk_config_set_str(&k->data, full);
    }
    return 0;
}

bool kk_config_default_path(char *out, size_t size)
{
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0] == '/')
        return kk_pathf(out, size, "%s/kikarinhas/kikarinhas.ini", xdg);
    const char *home = getenv("HOME");
    return home && kk_pathf(out, size, "%s/.config/kikarinhas/kikarinhas.ini", home);
}
