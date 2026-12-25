#ifndef UPLINK_H
#define UPLINK_H
#include <stdint.h>

void     uplink_init(void);
void     uplink_push(uint16_t seq, uint16_t mn, uint16_t mx, uint16_t avg);   /* may drop oldest */
void     uplink_step(void);                                                    /* send / ACK / retry */
uint32_t uplink_queued(void);
uint32_t uplink_lost(void);

#endif
