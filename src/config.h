#ifndef CONFIG_H
#define CONFIG_H
#include <stddef.h>
#include <stdint.h>

enum { CFG_PERIOD, CFG_WINDOW, CFG_GAIN, CFG_COUNT };

void        config_init(void);                           /* load from flash; defaults if never saved */
int32_t     config_get(int id);
const char *config_name(int id);
int32_t     config_min(int id);
int32_t     config_max(int id);
int         config_find(const char *name, size_t len);   /* -1 if unknown */
int         config_set(int id, int32_t v);               /* stores and persists; -1 if out of range */

#endif
