#ifndef COMPARISONS_API_H
#define COMPARISONS_API_H
#include <stddef.h>
#include <stdint.h>
int sign_i32(int32_t x);
uint32_t abs_u32(int32_t x);
int32_t clamp_i32(int32_t x, int32_t lo, int32_t hi);
size_t count_in_range(const int16_t *v, size_t n, int16_t lo, int16_t hi);
#endif
