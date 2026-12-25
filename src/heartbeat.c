/* Periodic "alive <n>" line on the console. Not persisted. */
#include <stdint.h>
#include "bsp.h"
#include "console.h"
#include "heartbeat.h"

static uint32_t period;   /* 0 = off */
static uint32_t last;     /* time of the beat command, or of the last alive line */
static uint32_t count;

void heartbeat_init(void)
{
    period = 0u;
    last = time_ms();
    count = 0u;
}

void heartbeat_set(uint32_t ms)
{
    period = ms;
    last = time_ms();
    count = 0u;
}

void heartbeat_step(void)
{
    uint32_t now = time_ms();

    if (period == 0u || (uint32_t)(now - last) < period) return;
    last = now;                          /* a late beat prints once; the next one counts from here */
    con_write("alive ", 6);
    console_put_u32(count++);
    con_write("\n", 1);
}
