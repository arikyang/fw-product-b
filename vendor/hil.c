/* 實機版的 bsp.h。設定保存在真的 Flash；時間、感測器與連線由測試控制。 */
#include <string.h>
#include "bsp.h"
#include "hil.h"
extern int sim_link_up, sim_adc;
extern uint32_t sim_now;
static int ack;
size_t con_read(char *b, size_t m) { size_t n = 0; int c; while (n < m && (c = hil_rx1()) >= 0) b[n++] = (char)c; return n; }
void con_write(const char *b, size_t n) { hil_tx(b, n); }
uint32_t time_ms(void) { return sim_now; }
int sensor_read(void) { return sim_adc; }
void link_send(const uint8_t *b, size_t n) { hil_frame(b, n); if (sim_link_up) ack = 1; }
void sim_late_ack(void) { ack = 1; }
int sim_ack_line(void) { return ack; }
int link_ack(void) { int a = ack; ack = 0; return a; }
#ifdef HIL_NV_RAM
void cfg_erase(int p) { if (p < 0 || p > 1) return; for (int i = 0; i < CFG_PAGE_SIZE; i++) { hil_op(); hil_keep.nv[p * 256 + i] = 0xff; } }
void cfg_program(int p, uint32_t o, const void *b, size_t n) { const uint8_t *q = b; if (p < 0 || p > 1 || o + n > 256) return; while (n--) { hil_op(); hil_keep.nv[(uint32_t)p * 256 + o++] &= *q++; } }
void cfg_read(int p, uint32_t o, void *b, size_t n) { if (p < 0 || p > 1 || o + n > 256) return; memcpy(b, hil_keep.nv + p * 256 + o, n); }
#else
void hil_factory(void)
{
    for (int p = 0; p < 2; p++)
        for (uint32_t i = 0; i < 0x1000u; i += 4) if (REG(HIL_PAGE(p) + i) != 0xFFFFFFFFu) { hil_flash_erase(p, 0); break; }
}
void cfg_erase(int p) { if (p < 0 || p > 1) return; hil_flash_erase_ops(p, CFG_PAGE_SIZE); }
void cfg_program(int p, uint32_t o, const void *b, size_t n) { if (p < 0 || p > 1 || o + n > 256) return; hil_flash_write(HIL_PAGE(p) + o, b, n); }
void cfg_read(int p, uint32_t o, void *b, size_t n) { if (p < 0 || p > 1 || o + n > 256) return; memcpy(b, (const void *)(HIL_PAGE(p) + o), n); }
#endif
