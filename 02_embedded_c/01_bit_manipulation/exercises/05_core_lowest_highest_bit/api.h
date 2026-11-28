#ifndef LOW_HIGH_API_H
#define LOW_HIGH_API_H
#include <stdint.h>
uint32_t lowest_set_bit(uint32_t x);
int ctz32(uint32_t x);
int fls32(uint32_t x);
uint32_t next_pow2(uint32_t x);
#endif
