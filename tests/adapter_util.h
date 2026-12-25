#ifndef UTIL_H
#define UTIL_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"

static inline int same(const char *got, const char *want) { return strcmp(got, want) == 0; }

static inline uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

/* Reference CRC-16/CCITT-FALSE, written independently of the product code. */
static inline uint16_t crc_ref(const uint8_t *p, size_t n)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint16_t)(p[i] << 8);
        for (int b = 0; b < 8; b++)
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}

/* Value after '=' in a "name=value" response. */
static inline long value_of(const char *s)
{
    const char *e = strchr(s, '=');
    return e ? atol(e + 1) : -1;
}

/* Checks a 12-byte packet: header, length, payload, and CRC bytes. */
static inline int packet_ok(const uint8_t *d, int len)
{
    return len == 12 && d[0] == 0x5A && d[1] == 8 &&
           crc_ref(d + 1, 9) == (uint16_t)((d[10] << 8) | d[11]);
}
#endif
