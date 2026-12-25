#ifndef SAMPLER_H
#define SAMPLER_H

void sampler_init(void);
void sampler_step(void);
void sampler_config_changed(int id);   /* discards the partial window; restarts timing for period */

#endif
