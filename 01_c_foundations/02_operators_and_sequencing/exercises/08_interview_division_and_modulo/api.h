#ifndef DIVISION_API_H
#define DIVISION_API_H
#include <stdint.h>
uint32_t div_ceil_u32(uint32_t a, uint32_t b);
uint32_t div_round_u32(uint32_t a, uint32_t b);
int32_t div_floor_i32(int32_t a, int32_t b);
uint32_t wrap_index(int32_t i, uint32_t n);
#endif
