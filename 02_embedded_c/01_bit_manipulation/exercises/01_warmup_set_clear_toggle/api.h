#ifndef BIT_BASIC_API_H
#define BIT_BASIC_API_H
#include <stdbool.h>
#include <stdint.h>
uint32_t bit_set(uint32_t reg, unsigned n);
uint32_t bit_clear(uint32_t reg, unsigned n);
uint32_t bit_toggle(uint32_t reg, unsigned n);
bool bit_test(uint32_t reg, unsigned n);
#endif
