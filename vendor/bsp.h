/* Data logger board support. */
#ifndef BSP_H
#define BSP_H
#include <stddef.h>
#include <stdint.h>
size_t   con_read(char *buf, size_t max);                   /* number of characters received, 0 if none */
void     con_write(const char *buf, size_t len);
uint32_t time_ms(void);                                     /* wraps at 2^32 */
int      sensor_read(void);                                 /* 0..4095 */
void     link_send(const uint8_t *buf, size_t len);
int      link_ack(void);                                    /* 1 once after an ACK arrived, then 0 */
/* configuration flash: two pages. Programming can only turn 1 bits into 0; erase sets a page to 0xFF.
 * Power loss can stop an erase or a program at any byte. */
#define  CFG_PAGES 2
#define  CFG_PAGE_SIZE 256
void     cfg_erase(int page);
void     cfg_program(int page, uint32_t off, const void *buf, size_t len);
void     cfg_read(int page, uint32_t off, void *buf, size_t len);
#endif
