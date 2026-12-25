/* 主迴圈遲到時的重播：replay.c 每 1 ms 都呼叫 app_step()，看不到卡住的情況，由這裡負責。
 * 時間一次跳過好幾毫秒才呼叫一次，把送出的封包連同時間算成一個值。搬移程式前後必須完全相同。 */
#include "simcore.h"
#include "check.h"

static uint32_t state, hash;
static int seed, stall;
static uint32_t rnd(uint32_t n) { state = state * 1664525u + 1013904223u; return (state >> 8) % n; }
static void mix(const void *p, size_t n) { const uint8_t *b = p; while (n--) hash = (hash ^ *b++) * 16777619u; }

static int run(void)
{
    char b[64], name[32], value[16];
    int period = 10 + (int)rnd(60), window = 1 + (int)rnd(3);   /* 分開呼叫，順序才不會隨編譯器改變 */
    snprintf(b, sizeof b, "set period %d\nset window %d\n", period, window);
    sim_type(b);
    for (int i = 0; i < 1500 && sim_nframes < 500; i++) {
        uint32_t late = stall && rnd(10) == 0 ? rnd(400) : 1 + rnd(stall ? 3 : 8);   /* 偶爾卡很久，或每次都晚一點 */
        sim_now += late;
        sim_adc = rnd(4096);
        if (rnd(150) == 0) {
            const char *name = rnd(2) ? "period" : "gain"; int value = 10 + (int)rnd(90); snprintf(b, sizeof b, "set %s %d\n", name, value);
            sim_type(b);
        }
        app_step();
    }
    for (int i = 0; i < sim_nframes; i++) { mix(&sim_frames[i].t, 4); mix(sim_frames[i].d, sim_frames[i].len); }
    CHECK_AS(sim_nframes > 20, "有足夠的封包可以比對");
    snprintf(name, sizeof name, "%s-seed%d", stall ? "stall" : "late", seed);
    snprintf(value, sizeof value, "%08x/%d", (unsigned)hash, sim_nframes);
    SAME(name, value);
    return 0;
}

int main(void)
{
    for (stall = 0; stall < 2; stall++)
        for (seed = 1; seed <= 60; seed++) {
            state = seed * 7919u + stall * 104729u; hash = 2166136261u;
            sim_factory();
            sim_start = rnd(2) ? 0u - rnd(5000) : rnd(1000);
            int r = sim_boot(run);
            if (r) return r;
        }
    return 0;
}
