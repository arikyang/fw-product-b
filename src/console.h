#ifndef CONSOLE_H
#define CONSOLE_H
#include <stdint.h>

void console_step(void);   /* reads all received characters and runs complete lines */
void console_put_u32(uint32_t v);   /* writes a decimal number, no newline */

#endif
