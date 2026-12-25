/* Test-control API and simulator internals. Product code must not include this file. */
#ifndef SIMCORE_H
#define SIMCORE_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "app.h"
#define SIM_POWERCUT 99
struct sim_frame { uint32_t t; int len; uint8_t d[64]; };
extern struct sim_frame sim_frames[512];      /* frames the product sent, oldest first */
extern int sim_nframes, sim_link_up, sim_adc, sim_fault, sim_pwm;
extern uint32_t sim_now, sim_start;           /* sim_start = clock value at the next boot */
void sim_factory(void);                       /* blank non-volatile memory */
int  sim_boot(int (*fn)(void));               /* new process: app_init(), then fn() */
void sim_powercut_at(long nth_byte);          /* power is lost while writing this byte, next boot only */
long sim_ops(void);                           /* bytes written/erased in the last boot */
void sim_run(uint32_t ms);                    /* per ms: clock +1, then app_step() */
void sim_type(const char *s);                 /* characters arriving on the console */
const char *sim_cmd(const char *line);        /* types line + LF, runs 2 ms, returns the output */
const char *sim_out(void);                    /* console output since the last call */
void sim_late_ack(void);                       /* an ACK arrives now, whatever was sent last; it stays pending until read */
int  sim_ack_line(void);                      /* 1 while an ACK has arrived and has not been read */
#endif
