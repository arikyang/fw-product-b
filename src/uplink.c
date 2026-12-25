#include "uplink.h"
#include "bsp.h"
#include "bytes.h"
#include "crc16.h"

#define QCAP          16u
#define ACK_TIMEOUT   300u
#define MAX_RESENDS   3u
#define PKT_LEN       12u

typedef struct { uint16_t seq, min, max, avg; } rec_t;

static rec_t    q[QCAP];
static uint32_t head;       /* oldest record; the one in flight while waiting */
static uint32_t count;
static int      waiting;
static uint32_t sent_at;
static uint32_t resends;
static uint32_t lost;

static void pop(void)
{
    head = (head + 1u) % QCAP;
    count--;
}

static void send_head(void)
{
    const rec_t *r = &q[head];
    uint8_t p[PKT_LEN];
    p[0] = 0x5A;
    p[1] = 8;
    put16(p + 2, r->seq);
    put16(p + 4, r->min);
    put16(p + 6, r->max);
    put16(p + 8, r->avg);
    uint16_t c = crc16_ccitt(p + 1, 9);     /* length byte through payload end */
    p[10] = (uint8_t)(c >> 8);
    p[11] = (uint8_t)c;
    link_send(p, PKT_LEN);
    waiting = 1;
    sent_at = time_ms();
}

void uplink_init(void)
{
    head = 0;
    count = 0;
    waiting = 0;
    sent_at = 0;
    resends = 0;
    lost = 0;
}

void uplink_push(uint16_t seq, uint16_t mn, uint16_t mx, uint16_t avg)
{
    if (count == QCAP) {
        /* Drop the oldest. If it was the one in flight, the next record is sent
         * by uplink_step() with fresh retry state. */
        pop();
        lost++;
        waiting = 0;
    }
    rec_t *r = &q[(head + count) % QCAP];
    r->seq = seq;
    r->min = mn;
    r->max = mx;
    r->avg = avg;
    count++;
}

void uplink_step(void)
{
    if (waiting) {
        if (link_ack()) {
            pop();
            waiting = 0;
        } else if ((uint32_t)(time_ms() - sent_at) >= ACK_TIMEOUT) {
            if (resends < MAX_RESENDS) {
                resends++;
                send_head();
            } else {
                pop();
                lost++;
                waiting = 0;
            }
        }
    }

    if (!waiting && count > 0) {
        resends = 0;
        send_head();
    }
}

uint32_t uplink_queued(void) { return count; }
uint32_t uplink_lost(void) { return lost; }
