#include "arq.h"
#include "bsp.h"
#include "bytepack.h"
#include "crc16.h"
#include "frame.h"
#include "uplink.h"

#define QCAP     16u
#define SENDS    4u         /* first transmission plus 3 resends */
#define PAY_LEN  8u
#define PKT_LEN  (PAY_LEN + FRAME_OVERHEAD)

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
    uint8_t pay[PAY_LEN];
    uint8_t p[PKT_LEN];
    bytes_put_le(pay + 0, r->seq, 2);
    bytes_put_le(pay + 2, r->min, 2);
    bytes_put_le(pay + 4, r->max, 2);
    bytes_put_le(pay + 6, r->avg, 2);
    (void)frame_build(p, sizeof p, 0x5A, pay, PAY_LEN, &CRC16_CCITT_FALSE);   /* header, length, payload, CRC big endian */
    link_send(p, PKT_LEN);
}

uint32_t uplink_queued(void) { return arq_count(&snd); }
uint32_t uplink_lost(void) { return arq_dropped(&snd); }
