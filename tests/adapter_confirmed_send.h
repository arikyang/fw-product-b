/* Adapter for shared/cases/*.c that test confirmed sending. */
#include "simcore.h"
#define CS_SENDS     4
#define CS_GIVEUP_MS 1200
#define CS_IDLE_MS   1000
static int  cs_boot(int (*fn)(void)) { sim_factory(); return sim_boot(fn); }
static void cs_setup(void) { sim_link_up = 0; sim_cmd("set period 500"); }
static void cs_run(uint32_t ms) { sim_run(ms); }
static int  cs_sent(void) { return sim_nframes; }
static int  cs_late_ack(void) { sim_late_ack(); return sim_ack_line(); }
