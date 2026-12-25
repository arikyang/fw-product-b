/*
 * Settings persistence.
 *
 * Two flash pages each hold at most one 14-byte record:
 *   0-1   magic 'C' 'F'
 *   2-5   seq (u32 LE), larger = newer
 *   6-7   period (u16 LE)
 *   8     window (u8)
 *   9-10  gain (u16 LE)
 *   11    pad, chosen so that the CRC is never 0xFFFF
 *   12-13 CRC-16 over bytes 0..11 (LE)
 *
 * Save: erase the page that does NOT hold the newest valid record, program
 * the body, then program the CRC last. A record is valid only if its CRC
 * matches and is not 0xFFFF (erased), so a torn write is never accepted.
 * A power cut at any byte leaves either the old record (still valid on the
 * other page) or the complete new one.
 */
#include "config.h"
#include "bsp.h"
#include "bytepack.h"
#include "crc16.h"

#define REC_LEN  14
#define BODY_LEN 12
#define CRC_OFF  12

static const char *const names[CFG_COUNT] = { "period", "window", "gain" };
static const int32_t mins[CFG_COUNT]     = { 10, 1, 1 };
static const int32_t maxs[CFG_COUNT]     = { 60000, 100, 1000 };
static const int32_t defs[CFG_COUNT]     = { 500, 10, 100 };

static int32_t vals[CFG_COUNT];
static int cur_page = -1;     /* page holding the newest valid record, -1 if none */
static uint32_t cur_seq;      /* 0 if none */

static void encode(uint8_t r[REC_LEN], uint32_t seq)
{
    r[0] = 'C';
    r[1] = 'F';
    bytes_put_le(r + 2, seq, 4);
    bytes_put_le(r + 6, (uint32_t)vals[CFG_PERIOD], 2);
    r[8] = (uint8_t)vals[CFG_WINDOW];
    bytes_put_le(r + 9, (uint32_t)vals[CFG_GAIN], 2);
    /* CRC is linear in the pad byte, so at most one pad value gives 0xFFFF. */
    for (unsigned pad = 0; pad < 256u; pad++) {
        r[11] = (uint8_t)pad;
        uint16_t c = (uint16_t)crc16_calc(&CRC16_CCITT_FALSE, r, BODY_LEN);
        if (c != 0xFFFFu) {
            bytes_put_le(r + CRC_OFF, c, 2);
            return;
        }
    }
}

static int decode(int page, int32_t out[CFG_COUNT], uint32_t *seq)
{
    uint8_t r[REC_LEN];
    cfg_read(page, 0, r, REC_LEN);
    if (r[0] != 'C' || r[1] != 'F') return 0;
    uint16_t stored = (uint16_t)bytes_get_le(r + CRC_OFF, 2);
    if (stored == 0xFFFFu || stored != crc16_calc(&CRC16_CCITT_FALSE, r, BODY_LEN)) return 0;
    out[CFG_PERIOD] = (int32_t)bytes_get_le(r + 6, 2);
    out[CFG_WINDOW] = r[8];
    out[CFG_GAIN]   = (int32_t)bytes_get_le(r + 9, 2);
    for (int i = 0; i < CFG_COUNT; i++) {
        if (out[i] < mins[i] || out[i] > maxs[i]) return 0;
    }
    *seq = bytes_get_le(r + 2, 4);
    return 1;
}

static void persist(void)
{
    int target = (cur_page < 0) ? 0 : 1 - cur_page;
    uint32_t seq = cur_seq + 1u;
    uint8_t r[REC_LEN];
    encode(r, seq);
    cfg_erase(target);
    cfg_program(target, 0, r, BODY_LEN);
    cfg_program(target, CRC_OFF, r + CRC_OFF, 2);
    cur_page = target;
    cur_seq = seq;
}

void config_init(void)
{
    int32_t t[CFG_COUNT];
    uint32_t s;

    for (int i = 0; i < CFG_COUNT; i++) vals[i] = defs[i];
    cur_page = -1;
    cur_seq = 0;
    for (int p = 0; p < CFG_PAGES; p++) {
        if (!decode(p, t, &s)) continue;
        if (cur_page < 0 || (int32_t)(s - cur_seq) > 0) {
            cur_page = p;
            cur_seq = s;
            for (int i = 0; i < CFG_COUNT; i++) vals[i] = t[i];
        }
    }
}

int32_t config_get(int id) { return vals[id]; }
const char *config_name(int id) { return names[id]; }
int32_t config_min(int id) { return mins[id]; }
int32_t config_max(int id) { return maxs[id]; }

int config_find(const char *name, size_t len)
{
    for (int id = 0; id < CFG_COUNT; id++) {
        size_t n = 0;
        while (names[id][n]) n++;
        if (n == len) {
            size_t i = 0;
            while (i < len && names[id][i] == name[i]) i++;
            if (i == len) return id;
        }
    }
    return -1;
}

int config_set(int id, int32_t v)
{
    if (id < 0 || id >= CFG_COUNT || v < mins[id] || v > maxs[id]) return -1;
    vals[id] = v;
    persist();
    return 0;
}
