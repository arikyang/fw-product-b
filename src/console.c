#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "bsp.h"
#include "config.h"
#include "console.h"
#include "sampler.h"
#include "uplink.h"

#define LINE_MAX 63u
#define TOK_MAX  4u

static char   line[LINE_MAX];
static size_t len;
static int    voided;

static void out(const char *s) { con_write(s, strlen(s)); }

static void out_u32(uint32_t v)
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

static int is_sep(char c) { return c == ' ' || c == '\t'; }

static int eq(const char *s, size_t n, const char *w)
{
    size_t m = strlen(w);
    return n == m && memcmp(s, w, m) == 0;
}

/* Optional single sign, then decimal digits only. Returns 0 on a format error. */
static int parse_value(const char *s, size_t n, int32_t *out_v)
{
    size_t i = 0;
    int neg = 0;
    int32_t v = 0;

    if (n == 0) return 0;
    if (s[0] == '+' || s[0] == '-') {
        neg = (s[0] == '-');
        i = 1;
    }
    if (i >= n) return 0;
    for (; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') return 0;
        if (v < 100000000) v = v * 10 + (s[i] - '0');
        else v = 1000000000;          /* saturate; always out of range */
    }
    *out_v = neg ? -v : v;
    return 1;
}

static void run_line(const char *s, size_t n)
{
    size_t st[TOK_MAX];
    size_t ln[TOK_MAX];
    size_t ntok = 0;
    size_t i = 0;

    while (i < n) {
        while (i < n && is_sep(s[i])) i++;
        if (i >= n) break;
        size_t b = i;
        while (i < n && !is_sep(s[i])) i++;
        if (ntok < TOK_MAX) {
            st[ntok] = b;
            ln[ntok] = i - b;
        }
        ntok++;
    }
    if (ntok == 0) return;

    if (eq(s + st[0], ln[0], "get")) {
        if (ntok != 2) { out("ERR args\n"); return; }
        int id = config_find(s + st[1], ln[1]);
        if (id < 0) { out("ERR name\n"); return; }
        out(config_name(id));
        out("=");
        out_u32((uint32_t)config_get(id));
        out("\n");
    } else if (eq(s + st[0], ln[0], "set")) {
        if (ntok != 3) { out("ERR args\n"); return; }
        int id = config_find(s + st[1], ln[1]);
        if (id < 0) { out("ERR name\n"); return; }
        int32_t v;
        if (!parse_value(s + st[2], ln[2], &v) || v < config_min(id) || v > config_max(id)) {
            out("ERR value\n");
            return;
        }
        if (config_set(id, v) != 0) { out("ERR value\n"); return; }
        sampler_config_changed(id);
        out("OK\n");
    } else if (eq(s + st[0], ln[0], "stats")) {
        if (ntok != 1) { out("ERR args\n"); return; }
        out("queued=");
        out_u32(uplink_queued());
        out(" lost=");
        out_u32(uplink_lost());
        out("\n");
    } else {
        out("ERR unknown\n");
    }
}

static void end_line(void)
{
    if (voided) {
        out("ERR toolong\n");
    } else if (len > 0) {
        run_line(line, len);
    }
    len = 0;
    voided = 0;
}

static void on_char(char c)
{
    uint8_t u = (uint8_t)c;

    if (u == '\r' || u == '\n') {
        end_line();
        return;
    }
    if (u == 0x08 || u == 0x7F) {
        if (!voided && len > 0) len--;
        return;
    }
    if (voided) return;
    if (len == LINE_MAX) {
        voided = 1;             /* sticky until the line ends */
        return;
    }
    line[len++] = c;
}

void console_step(void)
{
    char buf[16];
    size_t n;

    while ((n = con_read(buf, sizeof buf)) > 0) {
        for (size_t i = 0; i < n; i++) on_char(buf[i]);
    }
}
