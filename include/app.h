#ifndef APP_H
#define APP_H
void app_init(void);   /* once after every power-up */
void app_step(void);   /* called by the main loop about once per millisecond; must not block */
#endif
