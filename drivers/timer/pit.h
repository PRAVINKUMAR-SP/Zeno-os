#ifndef ZENO_PIT_H
#define ZENO_PIT_H

#include <stdint.h>

void pit_init(uint32_t frequency_hz);
uint64_t pit_get_ticks(void);
uint64_t pit_get_ms(void);
void pit_sleep_ms(uint64_t ms);

#endif
