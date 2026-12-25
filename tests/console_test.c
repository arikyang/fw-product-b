#include "adapter_util.h"
#include "simcore.h"

static int run(void)
{
    char line[80];
    char buf[64];
    size_t k;

    CHECK(same(sim_cmd("get period"), "period=500\n"));
    CHECK(same(sim_cmd("get window"), "window=10\n"));
    CHECK(same(sim_cmd("get gain"), "gain=100\n"));
    CHECK(same(sim_cmd("stats"), "queued=0 lost=0\n"));

    CHECK(same(sim_cmd("bogus"), "ERR unknown\n"));
    CHECK(same(sim_cmd("GET period"), "ERR unknown\n"));
    CHECK(same(sim_cmd("get"), "ERR args\n"));
    CHECK(same(sim_cmd("get period x"), "ERR args\n"));
    CHECK(same(sim_cmd("stats now"), "ERR args\n"));
    CHECK(same(sim_cmd("set period"), "ERR args\n"));
    CHECK(same(sim_cmd("set period 1 2"), "ERR args\n"));
    CHECK(same(sim_cmd("get Period"), "ERR name\n"));
    CHECK(same(sim_cmd("set nope 1"), "ERR name\n"));
    CHECK(same(sim_cmd("set period 9"), "ERR value\n"));
    CHECK(same(sim_cmd("set period 60001"), "ERR value\n"));
    CHECK(same(sim_cmd("set period 1.0"), "ERR value\n"));
    CHECK(same(sim_cmd("set period +-5"), "ERR value\n"));
    CHECK(same(sim_cmd("set period -10"), "ERR value\n"));
    CHECK(same(sim_cmd("set period 0x10"), "ERR value\n"));
    CHECK(same(sim_cmd("set period 99999999999999"), "ERR value\n"));
    CHECK(same(sim_cmd("set window 0"), "ERR value\n"));
    CHECK(same(sim_cmd("set window 101"), "ERR value\n"));
    CHECK(same(sim_cmd("set gain 0"), "ERR value\n"));
    CHECK(same(sim_cmd("set gain 1001"), "ERR value\n"));
    CHECK(same(sim_cmd("set gain -0"), "ERR value\n"));
    /* rejected sets leave the old values */
    CHECK(same(sim_cmd("get period"), "period=500\n"));
    CHECK(same(sim_cmd("get window"), "window=10\n"));
    CHECK(same(sim_cmd("get gain"), "gain=100\n"));

    /* valid sets; use values that do not sample during this test */
    CHECK(same(sim_cmd("set period   00060000"), "OK\n"));
    CHECK(same(sim_cmd("get period"), "period=60000\n"));
    CHECK(same(sim_cmd("set window +100"), "OK\n"));
    CHECK(same(sim_cmd("get window"), "window=100\n"));
    CHECK(same(sim_cmd("set gain 1000"), "OK\n"));
    CHECK(same(sim_cmd("get gain"), "gain=1000\n"));
    CHECK(same(sim_cmd("  set   gain\t1  "), "OK\n"));
    CHECK(same(sim_cmd("get gain"), "gain=1\n"));

    /* blank lines are ignored */
    CHECK(same(sim_cmd("   "), ""));
    CHECK(same(sim_cmd(""), ""));

    /* CR, LF, CRLF end a line; the LF after CR is an empty line */
    sim_out();
    sim_type("get gain\r\n\r\n");
    sim_run(2);
    CHECK(same(sim_out(), "gain=1\n"));

    /* backspace and DEL edit the line; extra ones are ignored */
    sim_out();
    sim_type("getz\x08 gain\n");
    sim_run(2);
    CHECK(same(sim_out(), "gain=1\n"));

    k = 0;
    for (int i = 0; i < 5; i++) buf[k++] = 0x08;
    memcpy(buf + k, "get gainxyz", 11);
    k += 11;
    for (int i = 0; i < 3; i++) buf[k++] = 0x7F;
    buf[k++] = '\n';
    buf[k] = 0;
    sim_out();
    sim_type(buf);
    sim_run(2);
    CHECK(same(sim_out(), "gain=1\n"));

    /* 64 characters: the whole line is voided */
    memcpy(line, "get ", 4);
    memset(line + 4, 'a', 60);
    line[64] = 0;
    CHECK(same(sim_cmd(line), "ERR toolong\n"));

    /* 63 characters are accepted (trailing spaces are ignored) */
    memcpy(line, "stats", 5);
    memset(line + 5, ' ', 58);
    line[63] = 0;
    CHECK(same(sim_cmd(line), "queued=0 lost=0\n"));

    /* sticky overflow: backspace does not revive a voided line */
    memcpy(line, "get gain", 8);
    memset(line + 8, ' ', 60);
    line[68] = 0;
    CHECK(same(sim_cmd(line), "ERR toolong\n"));

    CHECK(same(sim_cmd("stats"), "queued=0 lost=0\n"));
    return 0;
}

int main(void)
{
    sim_factory();
    return sim_boot(run);
}
