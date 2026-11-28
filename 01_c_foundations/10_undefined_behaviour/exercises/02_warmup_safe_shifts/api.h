#ifndef SAFE_SHIFTS_API_H
#define SAFE_SHIFTS_API_H
#include <stdint.h>
uint32_t bit_u32(unsigned n);
uint32_t shl_u32(uint32_t v, unsigned n);
uint32_t shr_u32(uint32_t v, unsigned n);
uint32_t mask_lo(unsigned width);
#endif
