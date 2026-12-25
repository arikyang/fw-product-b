#include "adapter_util.h"
#include "simcore.h"

/* No ACKs: resends at +300/+600/+900, give up at +1200, next record sent then. */
static int run_giveup(void)
{
    uint32_t tr;
    int n0, guard = 0;

    sim_link_up = 0;
    CHECK(same(sim_cmd("set window 100"), "OK\n"));
    CHECK(same(sim_cmd("set period 10"), "OK\n"));
    n0 = sim_nframes;
    while (sim_nframes == n0 && guard++ < 5000) sim_run(1);
    CHECK(sim_nframes == n0 + 1);
    tr = sim_frames[n0].t;
    while (sim_now < tr + 1210) sim_run(1);
    CHECK(sim_nframes == n0 + 5);
    CHECK(sim_frames[n0].t == tr && rd16(sim_frames[n0].d + 2) == 0);
    CHECK(sim_frames[n0 + 1].t == tr + 300 && rd16(sim_frames[n0 + 1].d + 2) == 0);
    CHECK(sim_frames[n0 + 2].t == tr + 600 && rd16(sim_frames[n0 + 2].d + 2) == 0);
    CHECK(sim_frames[n0 + 3].t == tr + 900 && rd16(sim_frames[n0 + 3].d + 2) == 0);
    CHECK(sim_frames[n0 + 4].t == tr + 1200 && rd16(sim_frames[n0 + 4].d + 2) == 1);
    CHECK(same(sim_cmd("stats"), "queued=1 lost=1\n"));
    return 0;
}

/* Window 1, no ACKs: the 17th record drops the in-flight oldest and sends the next. */
static int run_overflow(void)
{
    uint32_t tr;
    int n0;

    sim_link_up = 0;
    CHECK(same(sim_cmd("set window 1"), "OK\n"));
    CHECK(same(sim_cmd("set period 10"), "OK\n"));
    n0 = sim_nframes;
    while (sim_nframes == n0) sim_run(1);
    tr = sim_frames[n0].t;
    while (sim_now < tr + 155) sim_run(1);
    CHECK(same(sim_cmd("stats"), "queued=16 lost=0\n"));
    while (sim_now < tr + 165) sim_run(1);
    CHECK(same(sim_cmd("stats"), "queued=16 lost=1\n"));
    CHECK(sim_nframes == n0 + 2);
    CHECK(sim_frames[n0 + 1].t == tr + 160);
    CHECK(rd16(sim_frames[n0 + 1].d + 2) == 1);
    return 0;
}

/* ACKs arrive: each record sent once, in order, with valid packets. */
static int run_ack(void)
{
    int n0;
    int n;

    sim_link_up = 1;
    CHECK(same(sim_cmd("set window 1"), "OK\n"));
    CHECK(same(sim_cmd("set period 10"), "OK\n"));
    n0 = sim_nframes;
    sim_run(200);
    n = sim_nframes - n0;
    CHECK(n >= 15);
    for (int i = 0; i < n; i++) {
        const uint8_t *d = sim_frames[n0 + i].d;
        CHECK(packet_ok(d, sim_frames[n0 + i].len));
        CHECK(rd16(d + 2) == i);
        CHECK(rd16(d + 4) == 1000 && rd16(d + 6) == 1000 && rd16(d + 8) == 1000);
    }
    sim_run(20);
    CHECK(strstr(sim_cmd("stats"), "lost=0\n") != NULL);
    return 0;
}

/* Reference CRC check value. */
static int run_crc(void)
{
    CHECK(crc_ref((const uint8_t *)"123456789", 9) == 0x29B1);
    return 0;
}

int main(void)
{
    int r;

    sim_factory();
    r = sim_boot(run_crc);
    if (r) return r;
    sim_factory();
    r = sim_boot(run_giveup);
    if (r) return r;
    sim_factory();
    r = sim_boot(run_overflow);
    if (r) return r;
    sim_factory();
    r = sim_boot(run_ack);
    return r;
}
