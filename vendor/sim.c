#include "simcore.h"
#define NVSIZE 512
static struct shared { uint8_t nv[NVSIZE]; long ops, cut; } *S;
struct sim_frame sim_frames[512];
int sim_nframes, sim_link_up = 1, sim_adc = 1000, sim_fault, sim_pwm = -1;
uint32_t sim_now, sim_start;
static long armed;
static char rx[8192], txb[65536], ret[65536];
static int rxh, rxt, txn;
static int ack;
static void tx(const char *s, size_t n) { if (txn + n < sizeof(txb)) { memcpy(txb + txn, s, n); txn += n; } }
static int rx1(void) { return rxh == rxt ? -1 : (uint8_t)rx[rxh++]; }
static void op(void) { if (++S->ops == S->cut) _exit(SIM_POWERCUT); }
static void frame(const void *b, size_t n) { if (sim_nframes < 512 && n <= 64) { struct sim_frame *f = &sim_frames[sim_nframes++]; f->t = sim_now; f->len = n; memcpy(f->d, b, n); } }
void sim_factory(void)
{ if (!S) S = mmap(0, sizeof(*S), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); memset(S, 0, sizeof(*S)); memset(S->nv, 0xff, NVSIZE); }
int sim_boot(int (*fn)(void))
{
    S->ops = 0; S->cut = armed; armed = 0; fflush(stdout);
    pid_t p = fork();
    if (!p) { alarm(20); sim_now = sim_start; app_init(); int r = fn(); fflush(stdout); _exit(r & 0x7f); }
    int st; waitpid(p, &st, 0); return WIFEXITED(st) ? WEXITSTATUS(st) : 97;
}
void sim_powercut_at(long n) { armed = n; }
long sim_ops(void) { return S->ops; }
void sim_run(uint32_t ms) { while (ms--) { sim_now++; app_step(); } }
void sim_type(const char *s) { if (rxh == rxt) rxh = rxt = 0; while (*s && rxt < (int)sizeof(rx)) rx[rxt++] = *s++; }
const char *sim_out(void) { memcpy(ret, txb, txn); ret[txn] = 0; txn = 0; return ret; }
const char *sim_cmd(const char *l) { sim_out(); sim_type(l); sim_type("\n"); sim_run(2); return sim_out(); }
#include "bsp.h"
size_t con_read(char *b, size_t m) { size_t n = 0; int c; while (n < m && (c = rx1()) >= 0) b[n++] = c; return n; }
void con_write(const char *b, size_t n) { tx(b, n); }
uint32_t time_ms(void) { return sim_now; }
int sensor_read(void) { return sim_adc; }
void link_send(const uint8_t *b, size_t n) { frame(b, n); if (sim_link_up) ack = 1; }
void sim_late_ack(void) { ack = 1; }
int sim_ack_line(void) { return ack; }
int link_ack(void) { int a = ack; ack = 0; return a; }
void cfg_erase(int p) { if (p < 0 || p > 1) return; for (int i = 0; i < CFG_PAGE_SIZE; i++) { op(); S->nv[p * 256 + i] = 0xff; } }
void cfg_program(int p, uint32_t o, const void *b, size_t n) { const uint8_t *q = b; if (p < 0 || p > 1 || o + n > 256) return; while (n--) { op(); S->nv[p * 256 + o++] &= *q++; } }
void cfg_read(int p, uint32_t o, void *b, size_t n) { if (p < 0 || p > 1 || o + n > 256) return; memcpy(b, S->nv + p * 256 + o, n); }
