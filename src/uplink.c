#include "arq.h"
#include "bsp.h"
#include "bytepack.h"
#include "crc16.h"
#include "uplink.h"

#define QCAP     16u
#define SENDS    4u         /* first transmission plus 3 resends */
#define PKT_LEN  12u

typedef struct { uint16_t seq, min, max, avg; } rec_t;

static rec_t q[QCAP];
static arq_t snd;
static const uint16_t timeout_ms[SENDS] = { 300u, 300u, 300u, 300u };

static int ack_src(void *ctx) { (void)ctx; return link_ack(); }

void uplink_init(void) { arq_init(&snd, q, sizeof q[0], QCAP, timeout_ms, SENDS); }

void uplink_push(uint16_t seq, uint16_t mn, uint16_t mx, uint16_t avg)
{
    rec_t r = { seq, mn, mx, avg };
    (void)arq_push(&snd, &r, FIFO_EVICT_OLDEST);    /* full: the oldest record is dropped and counted */
}

void uplink_step(void)
{
    if (!arq_step(&snd, time_ms(), ack_src, NULL)) return;
    const rec_t *r = arq_front(&snd);
    uint8_t p[PKT_LEN];
    p[0] = 0x5A;
    p[1] = 8;
    bytes_put_le(p + 2, r->seq, 2);
    bytes_put_le(p + 4, r->min, 2);
    bytes_put_le(p + 6, r->max, 2);
    bytes_put_le(p + 8, r->avg, 2);
    uint16_t c = (uint16_t)crc16_calc(&CRC16_CCITT_FALSE, p + 1, 9);     /* length byte through payload end */
    p[10] = (uint8_t)(c >> 8);
    p[11] = (uint8_t)c;
    link_send(p, PKT_LEN);
}

uint32_t uplink_queued(void) { return arq_count(&snd); }
uint32_t uplink_lost(void) { return arq_dropped(&snd); }
