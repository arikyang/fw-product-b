#include "app.h"
#include "config.h"
#include "console.h"
#include "sampler.h"
#include "uplink.h"

void app_init(void)
{
    config_init();
    uplink_init();
    sampler_init();
}

void app_step(void)
{
    console_step();
    sampler_step();
    uplink_step();
}
