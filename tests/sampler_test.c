#include "adapter_util.h"
#include "simcore.h"

/* gain 150, window 4: 10,20,30,41 -> 15,30,45,61 -> min 15, max 61, avg 37 */
static int run_aggregate(void)
{
    int adc[4] = { 10, 20, 30, 41 };
    int n0;

    CHECK(same(sim_cmd("set window 4"), "OK\n"));
    CHECK(same(sim_cmd("set gain 150"), "OK\n"));
    CHECK(same(sim_cmd("set period 10"), "OK\n"));
    n0 = sim_nframes;
    for (int k = 0; k < 4; k++) {
        sim_adc = adc[k];
        sim_run(10);             /* exactly one sample per 10 ms block */
    }
    CHECK(sim_nframes == n0 + 1);
    {
        const uint8_t *d = sim_frames[n0].d;
        CHECK(packet_ok(d, sim_frames[n0].len));
        CHECK(rd16(d + 2) == 0);
        CHECK(rd16(d + 4) == 15);
        CHECK(rd16(d + 6) == 61);
        CHECK(rd16(d + 8) == 37);
    }
    sim_adc = 1000;
    return 0;
}

/* The partial window is discarded when window changes. */
static int run_discard(void)
{
    int n0;

    CHECK(same(sim_cmd("set window 4"), "OK\n"));
    CHECK(same(sim_cmd("set period 10"), "OK\n"));
    sim_adc = 100;
    sim_run(20);                 /* two samples of 100 into a window of 4 */
    sim_adc = 200;
    CHECK(same(sim_cmd("set window 2"), "OK\n"));
    n0 = sim_nframes;
    sim_run(20);
    CHECK(sim_nframes > n0);
    CHECK(rd16(sim_frames[n0].d + 4) == 200);
    CHECK(rd16(sim_frames[n0].d + 6) == 200);
    CHECK(rd16(sim_frames[n0].d + 8) == 200);
    sim_adc = 1000;
    return 0;
}

/* Changing period restarts timing from the change. */
static int run_period_restart(void)
{
    int n0;

    CHECK(same(sim_cmd("set window 1"), "OK\n"));
    n0 = sim_nframes;
    CHECK(same(sim_cmd("set period 100"), "OK\n"));
    while (sim_now < 150) sim_run(1);
    CHECK(sim_nframes == n0 + 1);
    CHECK(sim_frames[n0].t == 103);   /* set was applied at t=3 */
    return 0;
}

/* Samples keep coming across the time_ms() wrap. */
static int run_wrap(void)
{
    int n0;

    CHECK(same(sim_cmd("set window 1"), "OK\n"));
    n0 = sim_nframes;
    sim_run(3000);                 /* default period 500: six samples */
    CHECK(sim_nframes == n0 + 6);
    for (int i = 0; i < 6; i++) CHECK(rd16(sim_frames[n0 + i].d + 2) == i);
    CHECK(sim_frames[n0 + 5].t - sim_frames[n0].t == 2500u);   /* spacing holds across the wrap */
    CHECK(sim_frames[n0].t < 0x1000u);                         /* first sample is past the wrap */
    return 0;
}

int main(void)
{
    int r;

    sim_factory();
    r = sim_boot(run_aggregate);
    if (r) return r;
    sim_factory();
    r = sim_boot(run_discard);
    if (r) return r;
    sim_factory();
    r = sim_boot(run_period_restart);
    if (r) return r;
    sim_factory();
    sim_start = 0xFFFFFF00u;
    r = sim_boot(run_wrap);
    sim_start = 0;
    return r;
}
