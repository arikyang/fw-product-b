#include "app.h"
#include "changelog.h"
#include "config.h"
#include "console.h"
#include "heartbeat.h"
#include "sampler.h"
#include "uplink.h"

void app_init(void)
{
    config_init();
    changelog_init();
    heartbeat_init();
    uplink_init();
    sampler_init();
}

void app_step(void)
{
    console_step();
    heartbeat_step();
    sampler_step();
    uplink_step();
}
