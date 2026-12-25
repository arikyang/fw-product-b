#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "bsp.h"
#include "cmdline.h"
#include "changelog.h"
#include "config.h"
#include "console.h"
#include "heartbeat.h"
#include "sampler.h"
#include "uplink.h"

#define LINE_MAX 63u
#define TOK_MAX  4u

static char      line[LINE_MAX];
static cmdline_t cl = { line, LINE_MAX, 0u, CMDLINE_STICKY_OVERFLOW, 0u };

static void out(const char *s) { con_write(s, strlen(s)); }

void console_put_u32(uint32_t v)
{
    char t[10];
    char b[10];
    size_t n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    for (size_t i = 0; i < n; i++) b[i] = t[n - 1 - i];
    con_write(b, n);
}

static void out_u32(uint32_t v) { console_put_u32(v); }

/* Optional single sign, then decimal digits only. Returns 0 on a format error. */
static int parse_value(const char *s, size_t n, int64_t *out_v)
{
    uint32_t mag;
    int neg;

    if (cmdline_parse_num(s, n, CMDLINE_NUM_SIGN, &mag, &neg) != 0) return 0;
    *out_v = neg ? -(int64_t)mag : (int64_t)mag;     /* saturated magnitudes stay out of range */
    return 1;
}

static void run_line(const char *s, size_t n)
{
    cmdline_tok_t t[TOK_MAX];
    size_t ntok = cmdline_tokenize(s, n, t, TOK_MAX);

    if (ntok == 0) return;

    if (cmdline_is_word(&t[0], "get")) {
        if (ntok != 2) { out("ERR args\n"); return; }
        int id = config_find(t[1].p, t[1].n);
        if (id < 0) { out("ERR name\n"); return; }
        out(config_name(id));
        out("=");
        out_u32((uint32_t)config_get(id));
        out("\n");
    } else if (cmdline_is_word(&t[0], "set")) {
        if (ntok != 3) { out("ERR args\n"); return; }
        int id = config_find(t[1].p, t[1].n);
        if (id < 0) { out("ERR name\n"); return; }
        int64_t v;
        if (!parse_value(t[2].p, t[2].n, &v) || v < config_min(id) || v > config_max(id)) {
            out("ERR value\n");
            return;
        }
        if (config_set(id, (int32_t)v) != 0) { out("ERR value\n"); return; }
        changelog_add(id, (int32_t)v);
        sampler_config_changed(id);
        out("OK\n");
    } else if (cmdline_is_word(&t[0], "stats")) {
        if (ntok != 1) { out("ERR args\n"); return; }
        out("queued=");
        out_u32(uplink_queued());
        out(" lost=");
        out_u32(uplink_lost());
        out("\n");
    } else if (cmdline_is_word(&t[0], "log")) {
        if (ntok != 1) { out("ERR args\n"); return; }
        int id;
        int32_t v;
        if (!changelog_take(&id, &v)) { out("empty\n"); return; }
        do {
            out(config_name(id));
            out("=");
            out_u32((uint32_t)v);
            out("\n");
        } while (changelog_take(&id, &v));
    } else if (cmdline_is_word(&t[0], "beat")) {
        if (ntok != 2) { out("ERR args\n"); return; }
        int64_t v;
        if (!parse_value(t[1].p, t[1].n, &v) ||
            (v != 0 && (v < HEARTBEAT_MIN_MS || v > HEARTBEAT_MAX_MS))) {
            out("ERR value\n");
            return;
        }
        heartbeat_set((uint32_t)v);
        out("OK\n");
    } else {
        out("ERR unknown\n");
    }
}

void console_step(void)
{
    char buf[16];
    size_t n;

    while ((n = con_read(buf, sizeof buf)) > 0) {
        for (size_t i = 0; i < n; i++) {
            size_t len = 0;
            switch (cmdline_put(&cl, (uint8_t)buf[i], &len)) {
            case CMDLINE_LINE:
                run_line(line, len);
                break;
            case CMDLINE_TOOLONG:
                out("ERR toolong\n");
                break;
            default:
                break;
            }
        }
    }
}
