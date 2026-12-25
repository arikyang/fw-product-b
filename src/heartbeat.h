#ifndef HEARTBEAT_H
#define HEARTBEAT_H
#include <stdint.h>

#define HEARTBEAT_MIN_MS 100u
#define HEARTBEAT_MAX_MS 60000u

void heartbeat_init(void);              /* off after every power-up */
void heartbeat_set(uint32_t ms);        /* 0 turns it off; restarts timing and count. Caller checks the range. */
void heartbeat_step(void);              /* prints "alive <n>" when due; called once per app_step */

#endif
