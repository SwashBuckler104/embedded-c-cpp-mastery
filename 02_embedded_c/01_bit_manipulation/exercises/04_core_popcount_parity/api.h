#ifndef POPCOUNT_API_H
#define POPCOUNT_API_H
#include <stdint.h>
unsigned popcount_loop(uint32_t x);
unsigned popcount_swar(uint32_t x);
unsigned parity32(uint32_t x);
unsigned hamming_distance(uint32_t a, uint32_t b);
#endif
