#ifndef CHANGELOG_H
#define CHANGELOG_H
#include <stdint.h>

#define CHANGELOG_CAP 8u

void changelog_init(void);                              /* empty; RAM only, so it never survives a power-up */
void changelog_add(int id, int32_t v);                  /* records a successful set; drops the oldest when full */
int  changelog_take(int *id, int32_t *v);               /* pops the oldest entry; 0 if none */

#endif
