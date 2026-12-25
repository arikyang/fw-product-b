/* 隨機輸入重播：把主控台的文字與送出的封包，連同時間，整段算成一個值。搬移程式前後必須完全相同。
 * 不包含斷電。斷電要落在第幾個位元組，取決於保存的格式，由其他測試負責。 */
#include "simcore.h"
#include "check.h"

static const char *const words[] = { "get", "set", "stats", "period", "window", "gain" };
static const char *const numbers[] = { "0", "1", "-1", "+5", "99", "100", "0x10", "12abc", "-", "501", "4095", "60000",
                                       "60001", "99999999999", "4294967297", "007", "1.5" };
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static uint32_t state, hash;
static int seed, boot;
static uint32_t rnd(uint32_t n) { state = state * 1664525u + 1013904223u; return (state >> 8) % n; }
static void mix(const void *p, size_t n) { const uint8_t *b = p; while (n--) hash = (hash ^ *b++) * 16777619u; }

static void word(char *o)
{
    uint32_t k = rnd(20);
    if (k < 13) strcpy(o, words[rnd(COUNT(words))]);
    else if (k < 17) strcpy(o, numbers[rnd(COUNT(numbers))]);
    else sprintf(o, "%d", (int)rnd(k == 17 ? 70000 : 600) - (k == 19 ? 300 : 0));
}

static void type_line(void)
{
    static const char *const ends[] = { "\n", "\n", "\n", "\r\n", "\r" };
    char b[400] = "", w[64];
    if (rnd(12) == 0) { for (int m = 40 + rnd(30); m > 0; m--) strcat(b, "a"); if (rnd(2)) strcat(b, "\b\b\b\b"); }
    else if (rnd(2)) { const char *name = words[3 + rnd(3)]; uint32_t top = rnd(2) ? 1200 : 130; snprintf(b, sizeof b, "set %s %d", name, (int)rnd(top) - 20);   /* 分開呼叫，順序才不會隨編譯器改變 */ }
    else for (int n = 1 + rnd(3); n > 0; n--) { word(w); strcat(b, w); if (n > 1) strcat(b, rnd(6) ? " " : " \t "); }
    if (rnd(8) == 0) strcat(b, "zz\b\x7f");
    strcat(b, ends[rnd(COUNT(ends))]);
    sim_type(b);
}

static int run(void)
{
    char name[32], value[16], fast[64];
    int seen = 0;
    int period = 10 + (int)rnd(90), window = 1 + (int)rnd(4); snprintf(fast, sizeof fast, "set period %d\nset window %d\n", period, window); sim_type(fast);                     /* 先調快，才有夠多資料可以比 */
    for (int i = 0; i < 160 && sim_nframes < 480; i++) {
        uint32_t k = rnd(10);
        if (k < 6) type_line();
        else if (k == 6) sim_link_up = rnd(3) > 0;
        else if (k == 7) sim_adc = rnd(4096);
        else if (k == 8) sim_late_ack();
        for (uint32_t m = rnd(5) ? rnd(40) : rnd(900); m > 0; m--) {
            sim_run(1);
            const char *o = sim_out();
            if (*o) { mix(&sim_now, sizeof sim_now); mix(o, strlen(o)); }
            for (; seen < sim_nframes; seen++) { mix(&sim_frames[seen].t, 4); mix(sim_frames[seen].d, sim_frames[seen].len); }
        }
    }
    snprintf(name, sizeof name, "seed%d-boot%d", seed, boot);
    snprintf(value, sizeof value, "%08x/%d", (unsigned)hash, seen);
    SAME(name, value);
    return 0;
}

int main(void)
{
    for (seed = 1; seed <= 60; seed++) {
        sim_factory();
        for (boot = 0; boot < 3; boot++) {              /* 設定要跨越重新上電 */
            state = seed * 7919u + boot * 104729u; hash = 2166136261u;
            sim_start = rnd(2) ? 0u - rnd(9000) : rnd(1000);
            int r = sim_boot(run);
            if (r) return r;
        }
    }
    return 0;
}
