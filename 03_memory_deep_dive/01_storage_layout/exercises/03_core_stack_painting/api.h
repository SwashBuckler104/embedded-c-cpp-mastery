#ifndef STACK_PAINT_API_H
#define STACK_PAINT_API_H
#include <stddef.h>
#include <stdint.h>
#define STACK_PAINT 0xA5A5A5A5u
void stack_paint(uint32_t *lo, uint32_t *hi);
size_t stack_high_water_bytes(const uint32_t *lo, const uint32_t *hi);
size_t stack_free_bytes(const uint32_t *lo, const uint32_t *hi);
#endif
