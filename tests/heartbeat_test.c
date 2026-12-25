/* D7：心跳。beat <ms> 設定間隔，0 關閉；第一次在指令之後 <ms>；n 從 0 計數；
 * 遲到只印一次，下一次從實際印出的時間起算；時間溢位不受影響；不跨越重新上電。 */
#include "adapter_util.h"
#include "simcore.h"

typedef struct { uint32_t t, n; } alive_t;
static alive_t al[64];
static int nal;
static uint32_t cmd_t;

static void scan(const char *o)
{
    for (const char *p = o; (p = strstr(p, "alive ")) != NULL; p += 6) {
        if (nal < 64) {
            al[nal].t = sim_now;
            al[nal].n = (uint32_t)strtoul(p + 6, NULL, 10);
        }
        nal++;
    }
}

/* Runs ms milliseconds and records every alive line. */
static void tick(uint32_t ms)
{
    while (ms--) {
        sim_run(1);
        scan(sim_out());
    }
}

/* Types a line; the console handles it in the next millisecond. Returns its response. */
static const char *cmd(const char *line)
{
    static char r[256];
    sim_out();
    sim_type(line);
    sim_type("\n");
    sim_run(1);
    cmd_t = sim_now;
    const char *o = sim_out();
    scan(o);
    strncpy(r, o, sizeof r - 1);
    r[sizeof r - 1] = 0;
    return r;
}

static void reset(void) { nal = 0; }

/* Checks alive line i: number i + base, at origin + (i + 1) * period. */
static int grid_ok(int from, int count, uint32_t origin, uint32_t period)
{
    for (int i = 0; i < count; i++) {
        alive_t a = al[from + i];
        if (a.n != (uint32_t)i) return 0;
        if (a.t - origin != period * (uint32_t)(i + 1)) return 0;
    }
    return 1;
}

static int boot1(void)
{
    /* 上電後預設關閉 */
    tick(300);
    CHECK(nal == 0);

    /* 錯誤：參數個數、格式、超出範圍，原本不變（仍為關閉） */
    CHECK(same(cmd("beat"), "ERR args\n"));
    CHECK(same(cmd("beat 100 1"), "ERR args\n"));
    CHECK(same(cmd("beat 99"), "ERR value\n"));
    CHECK(same(cmd("beat 1"), "ERR value\n"));
    CHECK(same(cmd("beat 60001"), "ERR value\n"));
    CHECK(same(cmd("beat -100"), "ERR value\n"));
    CHECK(same(cmd("beat 1.5"), "ERR value\n"));
    CHECK(same(cmd("beat 0x10"), "ERR value\n"));
    CHECK(same(cmd("beat 99999999999999"), "ERR value\n"));
    CHECK(same(cmd("beat abc"), "ERR value\n"));
    tick(300);
    CHECK(nal == 0);

    /* beat 100：第一次在指令後 100 ms，之後每 100 ms，n 從 0 開始 */
    reset();
    CHECK(same(cmd("beat 100"), "OK\n"));
    uint32_t t0 = cmd_t;
    tick(350);
    CHECK_AS(nal == 3, "beat 100: three lines in 350 ms");
    CHECK_AS(nal >= 3 && grid_ok(0, 3, t0, 100), "beat 100: n and times on the 100 ms grid");

    /* 格式錯誤或超出範圍不改變原本的心跳 */
    reset();
    CHECK(same(cmd("beat 50"), "ERR value\n"));
    CHECK(same(cmd("beat 60001"), "ERR value\n"));
    tick(300);   /* 從 +350 到 +650：+400、+500、+600 */
    CHECK_AS(nal == 3, "beat 100 kept after errors: three lines");
    CHECK_AS(nal == 3 && al[0].n == 3 && al[0].t - t0 == 400 &&
             al[1].n == 4 && al[1].t - t0 == 500 && al[2].n == 5 && al[2].t - t0 == 600,
             "beat 100 kept after errors: n=3,4,5 at +400,+500,+600");

    /* 重新下 beat 會重新計時，n 重新從 0 開始 */
    reset();
    CHECK(same(cmd("beat 200"), "OK\n"));
    uint32_t t1 = cmd_t;
    tick(450);
    CHECK_AS(nal == 2, "beat 200: two lines in 450 ms");
    CHECK_AS(nal >= 2 && grid_ok(0, 2, t1, 200), "beat 200: restarted at the command, n from 0");

    reset();
    CHECK(same(cmd("beat 100"), "OK\n"));
    uint32_t t2 = cmd_t;
    tick(150);
    CHECK_AS(nal == 1 && al[0].n == 0 && al[0].t - t2 == 100, "beat 100 again: n back to 0 at +100");
    reset();
    CHECK(same(cmd("beat 100"), "OK\n"));
    uint32_t t3 = cmd_t;
    tick(250);
    CHECK_AS(nal == 2 && grid_ok(0, 2, t3, 100), "beat re-issued mid-period: restarts at the command");

    /* beat 0 關閉 */
    reset();
    CHECK(same(cmd("beat 0"), "OK\n"));
    tick(500);
    CHECK(nal == 0);

    /* 主迴圈遲到：只印一次，下一次從實際印出的時間起算 */
    CHECK(same(cmd("beat 100"), "OK\n"));
    reset();
    uint32_t t4 = cmd_t;
    sim_now += 450;          /* 主迴圈停了 450 ms，之後只跑一次 */
    scan(sim_out());
    sim_run(1);
    scan(sim_out());
    CHECK_AS(nal == 1 && al[0].n == 0 && al[0].t - t4 == 451, "stall: one late line, not a catch-up burst");
    tick(250);               /* 從 +451 到 +701：下一次在 +551、+651，不補印 */
    CHECK_AS(nal == 3 && al[1].n == 1 && al[1].t - t4 == 551 && al[2].n == 2 && al[2].t - t4 == 651,
             "stall: next lines 100 ms apart from the late one, no catch-up");
    CHECK(same(cmd("beat 0"), "OK\n"));
    return 0;
}

static int boot2(void)
{
    /* 不跨越重新上電：新的一次開機又是關閉 */
    tick(300);
    CHECK(nal == 0);
    return 0;
}

static int boot3(void)
{
    /* 時間溢位歸零：從接近 2^32 的時間開始 */
    nal = 0;
    CHECK(same(cmd("beat 100"), "OK\n"));
    uint32_t t = cmd_t;
    tick(350);
    CHECK_AS(nal == 3 && grid_ok(0, 3, t, 100), "wrap: 100 ms grid across the 2^32 rollover");
    CHECK(same(cmd("beat 0"), "OK\n"));
    return 0;
}

int main(void)
{
    sim_factory();
    int r = sim_boot(boot1);
    if (r) return r;
    r = sim_boot(boot2);
    if (r) return r;
    sim_start = 0u - 150u;     /* 開機後約 150 ms 溢位 */
    return sim_boot(boot3);
}
