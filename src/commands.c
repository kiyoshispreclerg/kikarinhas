/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "commands.h"

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MAX_ALIASES 8
#define MAX_WORD 64
#define MAX_ARGS 256

typedef struct {
    char *names[1 + MAX_ALIASES]; /* [0] is the canonical name */
    int n_names;
    kk_cmd_fn fn;
    char *data;
    double user_cd, global_cd;
    kk_role role;
    char *group; /* cooldowns are kept under this name; NULL = own name */
    char *help;  /* usage line for the help command, or NULL */
    kk_cmd_params params;
    long cost;
    struct arg_cost {
        char *arg;
        long cost;
    } *arg_costs; /* by argument: one sound of !sound */
    int n_arg_costs;
} command;

/* When someone may use a command again, keyed by hash(command, person). */
typedef struct {
    uint64_t hash;
    double until;
} cooldown;

struct kk_commands {
    void *ud;
    command *cmds;
    int count, cap;
    kk_cmd_fn fallback;
    double fallback_cd;
    long fallback_cost;
    cooldown *cds;
    int n_cds, cap_cds;
    kk_trust_fn trust;
    void *trust_ud;
    kk_balance_fn balance;
    kk_charge_fn charge;
    void *wallet_ud;
    long last_cost;
};

kk_commands *kk_commands_new(void *ud)
{
    kk_commands *c = calloc(1, sizeof *c);
    if (c)
        c->ud = ud;
    return c;
}

void *kk_commands_ud(const kk_commands *c)
{
    return c->ud;
}

void kk_commands_free(kk_commands *c)
{
    if (!c)
        return;
    for (int i = 0; i < c->count; i++) {
        for (int k = 0; k < c->cmds[i].n_names; k++)
            free(c->cmds[i].names[k]);
        free(c->cmds[i].data);
        free(c->cmds[i].params.sound);
        free(c->cmds[i].group);
        free(c->cmds[i].help);
        for (int k = 0; k < c->cmds[i].n_arg_costs; k++)
            free(c->cmds[i].arg_costs[k].arg);
        free(c->cmds[i].arg_costs);
    }
    free(c->cmds);
    free(c->cds);
    free(c);
}

static command *find(kk_commands *c, const char *word)
{
    for (int i = 0; i < c->count; i++)
        for (int k = 0; k < c->cmds[i].n_names; k++)
            if (strcmp(c->cmds[i].names[k], word) == 0)
                return &c->cmds[i];
    return NULL;
}

int kk_commands_add(kk_commands *c, const char *name, kk_cmd_fn fn,
                    const char *data, double user_cooldown,
                    double global_cooldown, kk_role role)
{
    command *cmd = find(c, name);
    if (cmd && strcmp(cmd->names[0], name) != 0)
        return -1; /* the word is someone else's alias */
    if (!cmd) {
        if (c->count == c->cap) {
            int cap = c->cap ? c->cap * 2 : 16;
            command *nc = realloc(c->cmds, (size_t)cap * sizeof *nc);
            if (!nc)
                return -1;
            c->cmds = nc;
            c->cap = cap;
        }
        cmd = &c->cmds[c->count];
        memset(cmd, 0, sizeof *cmd);
        if (!(cmd->names[0] = strdup(name)))
            return -1;
        cmd->n_names = 1;
        c->count++;
    }
    free(cmd->data);
    cmd->data = data ? strdup(data) : NULL;
    free(cmd->params.sound);
    cmd->params = KK_CMD_PARAMS_DEFAULT;
    cmd->cost = 0;
    cmd->fn = fn;
    cmd->user_cd = user_cooldown;
    cmd->global_cd = global_cooldown;
    cmd->role = role;
    return 0;
}

bool kk_commands_has(kk_commands *c, const char *word)
{
    return find(c, word) != NULL;
}

int kk_commands_set_group(kk_commands *c, const char *name, const char *group)
{
    command *cmd = find(c, name);
    char *g = group ? strdup(group) : NULL;
    if (!cmd || (group && !g)) {
        free(g);
        return -1;
    }
    free(cmd->group);
    cmd->group = g;
    return 0;
}

int kk_commands_set_params(kk_commands *c, const char *name, const kk_cmd_params *p)
{
    command *cmd = find(c, name);
    if (!cmd)
        return -1;
    char *sound = p->sound ? strdup(p->sound) : NULL;
    if (p->sound && !sound)
        return -1;
    free(cmd->params.sound);
    cmd->params = *p;
    cmd->params.sound = sound; /* the table owns its copy */
    return 0;
}

int kk_commands_set_help(kk_commands *c, const char *name, const char *text)
{
    command *cmd = find(c, name);
    char *h = text ? strdup(text) : NULL;
    if (!cmd || (text && !h)) {
        free(h);
        return -1;
    }
    free(cmd->help);
    cmd->help = h;
    return 0;
}

void kk_commands_each_help(const kk_commands *c, kk_role role,
                           void (*fn)(const char *text, void *ud), void *ud)
{
    for (int i = 0; i < c->count; i++)
        if (c->cmds[i].help && role >= c->cmds[i].role)
            fn(c->cmds[i].help, ud);
}

int kk_commands_alias(kk_commands *c, const char *name, const char *alias)
{
    command *cmd = find(c, name);
    if (!cmd || find(c, alias) || cmd->n_names == 1 + MAX_ALIASES)
        return -1;
    if (!(cmd->names[cmd->n_names] = strdup(alias)))
        return -1;
    cmd->n_names++;
    return 0;
}

void kk_commands_set_fallback(kk_commands *c, kk_cmd_fn fn,
                              double user_cooldown)
{
    c->fallback = fn;
    c->fallback_cd = user_cooldown;
}

void kk_commands_set_fallback_cost(kk_commands *c, long cost)
{
    c->fallback_cost = cost;
}

kk_role kk_role_of(unsigned badges)
{
    if (badges & KK_BADGE_OWNER)
        return KK_ROLE_OWNER;
    if (badges & KK_BADGE_MOD)
        return KK_ROLE_MOD;
    if (badges & KK_BADGE_MEMBER)
        return KK_ROLE_MEMBER;
    return KK_ROLE_ANYONE;
}

void kk_commands_set_wallet(kk_commands *c, kk_balance_fn balance, kk_charge_fn charge,
                            void *ud)
{
    c->balance = balance;
    c->charge = charge;
    c->wallet_ud = ud;
}

int kk_commands_set_cost(kk_commands *c, const char *name, const char *arg, long cost)
{
    command *cmd = find(c, name);
    if (!cmd)
        return -1;
    if (!arg) {
        cmd->cost = cost;
        return 0;
    }
    for (int i = 0; i < cmd->n_arg_costs; i++)
        if (strcasecmp(cmd->arg_costs[i].arg, arg) == 0) {
            cmd->arg_costs[i].cost = cost;
            return 0;
        }
    struct arg_cost *na =
        realloc(cmd->arg_costs, (size_t)(cmd->n_arg_costs + 1) * sizeof *na);
    if (!na)
        return -1;
    cmd->arg_costs = na;
    if (!(na[cmd->n_arg_costs].arg = strdup(arg)))
        return -1;
    na[cmd->n_arg_costs++].cost = cost;
    return 0;
}

long kk_commands_last_cost(const kk_commands *c)
{
    return c->last_cost;
}

long kk_commands_cost(const kk_commands *c, const char *name)
{
    for (int i = 0; i < c->count; i++)
        if (strcmp(c->cmds[i].names[0], name) == 0)
            return c->cmds[i].cost;
    return 0;
}

/* The cost of running cmd with this argument: the argument's own, else the
 * command's. */
static long cost_of(const command *cmd, const char *arg)
{
    char word[MAX_WORD];
    size_t n = strcspn(arg, " \t");
    if (n < sizeof word) {
        memcpy(word, arg, n);
        word[n] = '\0';
        for (int i = 0; i < cmd->n_arg_costs; i++)
            if (strcasecmp(cmd->arg_costs[i].arg, word) == 0)
                return cmd->arg_costs[i].cost;
    }
    return cmd->cost;
}

void kk_commands_set_trust(kk_commands *c, kk_trust_fn fn, void *ud)
{
    c->trust = fn;
    c->trust_ud = ud;
}

kk_role kk_commands_role(const kk_commands *c, const kk_chat_msg *msg,
                         const char *user_key)
{
    kk_role r = kk_role_of(msg->badges);
    if (r < KK_ROLE_TRUSTED && c->trust && user_key && c->trust(c->trust_ud, user_key))
        r = KK_ROLE_TRUSTED;
    return r;
}

/* ---- cooldowns ----------------------------------------------------------- */

static uint64_t hash2(const char *a, const char *b)
{
    uint64_t h = 1469598103934665603ULL;
    for (; *a; a++)
        h = (h ^ (unsigned char)*a) * 1099511628211ULL;
    h = (h ^ 0xff) * 1099511628211ULL;
    for (; *b; b++)
        h = (h ^ (unsigned char)*b) * 1099511628211ULL;
    return h;
}

static double user_until(const kk_commands *c, uint64_t h)
{
    for (int i = 0; i < c->n_cds; i++)
        if (c->cds[i].hash == h)
            return c->cds[i].until;
    return 0.0;
}

static void set_user_until(kk_commands *c, uint64_t h, double until, double now)
{
    for (int i = 0; i < c->n_cds; i++)
        if (c->cds[i].hash == h) {
            c->cds[i].until = until;
            return;
        }
    /* Drop expired entries before growing. */
    if (c->n_cds == c->cap_cds) {
        int kept = 0;
        for (int i = 0; i < c->n_cds; i++)
            if (c->cds[i].until > now)
                c->cds[kept++] = c->cds[i];
        c->n_cds = kept;
    }
    if (c->n_cds == c->cap_cds) {
        int cap = c->cap_cds ? c->cap_cds * 2 : 64;
        cooldown *nc = realloc(c->cds, (size_t)cap * sizeof *nc);
        if (!nc)
            return;
        c->cds = nc;
        c->cap_cds = cap;
    }
    c->cds[c->n_cds++] = (cooldown){h, until};
}

/* ---- dispatch ------------------------------------------------------------ */

/* Skips "!" or the full-width "！" (EF BC 81). NULL if neither. */
static const char *after_prefix(const char *text)
{
    while (isspace((unsigned char)*text))
        text++;
    if (*text == '!')
        return text + 1;
    if (strncmp(text, "\xEF\xBC\x81", 3) == 0)
        return text + 3;
    return NULL;
}

static void trim_copy(char *dst, size_t size, const char *src)
{
    while (isspace((unsigned char)*src))
        src++;
    size_t n = strlen(src);
    while (n && isspace((unsigned char)src[n - 1]))
        n--;
    if (n >= size)
        n = size - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static void lower_ascii(char *s)
{
    for (; *s; s++)
        *s = (char)tolower((unsigned char)*s);
}

kk_cmd_result kk_commands_handle(kk_commands *c, const kk_chat_msg *msg,
                                 const char *user_key, double now)
{
    const char *p = after_prefix(msg->text);
    if (!p || !*p || isspace((unsigned char)*p))
        return KK_CMD_NONE;

    char word[MAX_WORD];
    size_t n = strcspn(p, " \t");
    if (n >= sizeof word)
        return KK_CMD_NONE;
    memcpy(word, p, n);
    word[n] = '\0';
    lower_ascii(word);

    char args[MAX_ARGS];
    kk_role role = kk_commands_role(c, msg, user_key);
    command *cmd = find(c, word);
    kk_cmd_call call = {.msg = msg, .user_key = user_key, .ud = c->ud,
                        .commands = c, .args = args, .role = role};
    uint64_t h;

    if (cmd) {
        if (role < cmd->role)
            return KK_CMD_DENIED;
        const char *cd_name = cmd->group ? cmd->group : cmd->names[0];
        h = hash2(cd_name, user_key);
        /* Everybody's cooldown: the same table, under a key no person has. */
        uint64_t hg = hash2(cd_name, "\x01");
        /* The channel owner is never kept waiting. */
        if (role != KK_ROLE_OWNER &&
            (now < user_until(c, hg) || now < user_until(c, h)))
            return KK_CMD_COOLDOWN;
        trim_copy(args, sizeof args, p + n);
        call.name = cmd->names[0];
        call.data = cmd->data;
        call.params = &cmd->params;
        long cost = cost_of(cmd, cmd->data ? cmd->data : args);
        c->last_cost = cost;
        bool pays = cost > 0 && role != KK_ROLE_OWNER && c->balance;
        if (pays && c->balance(c->wallet_ud, user_key) < cost)
            return KK_CMD_POOR;
        if (!cmd->fn(&call))
            return KK_CMD_FAILED;
        if (pays && c->charge)
            c->charge(c->wallet_ud, user_key, cost);
        if (cmd->global_cd > 0)
            set_user_until(c, hg, now + cmd->global_cd, now);
        set_user_until(c, h, now + cmd->user_cd, now);
        return KK_CMD_RAN;
    }

    if (!c->fallback)
        return KK_CMD_NONE;
    /* "!agnes tachyon": the whole text is the argument. */
    trim_copy(args, sizeof args, p);
    lower_ascii(args);
    call.name = "";
    kk_cmd_params defaults = KK_CMD_PARAMS_DEFAULT;
    call.params = &defaults;
    h = hash2("", user_key);
    /* Can't tell yet whether "!xyz" is a name: while cooling down, let it
     * through as a normal message rather than swallow it. */
    if (role != KK_ROLE_OWNER && now < user_until(c, h))
        return KK_CMD_NONE;
    bool pays = c->fallback_cost > 0 && role != KK_ROLE_OWNER && c->balance;
    c->last_cost = c->fallback_cost;
    if (pays && c->balance(c->wallet_ud, user_key) < c->fallback_cost)
        return KK_CMD_NONE;
    if (!c->fallback(&call))
        return KK_CMD_NONE; /* "!xyz" that means nothing: a normal message */
    if (pays && c->charge)
        c->charge(c->wallet_ud, user_key, c->fallback_cost);
    set_user_until(c, h, now + c->fallback_cd, now);
    return KK_CMD_RAN;
}
