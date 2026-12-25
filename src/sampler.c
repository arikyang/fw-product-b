#include <stdint.h>
#include "bsp.h"
#include "config.h"
#include "sampler.h"
#include "uplink.h"

static uint32_t last_sample;
static uint32_t acc_n;
static uint32_t acc_min, acc_max, acc_sum;
static uint16_t next_seq;

void sampler_init(void)
{
    last_sample = time_ms();
    acc_n = 0;
    next_seq = 0;
}

void sampler_config_changed(int id)
{
    acc_n = 0;
    if (id == CFG_PERIOD) last_sample = time_ms();
}

static void take_sample(void)
{
    int raw = sensor_read();
    if (raw < 0) raw = 0;
    if (raw > 4095) raw = 4095;
    uint32_t v = ((uint32_t)raw * (uint32_t)config_get(CFG_GAIN)) / 100u;

    if (acc_n == 0) {
        acc_min = v;
        acc_max = v;
        acc_sum = 0;
    }
    if (v < acc_min) acc_min = v;
    if (v > acc_max) acc_max = v;
    acc_sum += v;
    acc_n++;

    if (acc_n >= (uint32_t)config_get(CFG_WINDOW)) {
        uplink_push(next_seq++, (uint16_t)acc_min, (uint16_t)acc_max,
                    (uint16_t)(acc_sum / acc_n));
        acc_n = 0;
    }
}

void sampler_step(void)
{
    uint32_t now = time_ms();
    uint32_t period = (uint32_t)config_get(CFG_PERIOD);

    if ((uint32_t)(now - last_sample) < period) return;
    last_sample += period;
    if ((uint32_t)(now - last_sample) >= period) last_sample = now;   /* resync after a long stall */
    take_sample();
}
