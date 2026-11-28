#ifndef WRAP_TICKS_API_H
#define WRAP_TICKS_API_H
#include <stdbool.h>
#include <stdint.h>
bool ticks_elapsed(uint32_t now, uint32_t start, uint32_t timeout);
bool tick_after(uint32_t a, uint32_t b);
uint32_t ticks_until(uint32_t now, uint32_t deadline);
#endif
