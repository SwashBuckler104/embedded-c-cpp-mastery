#include "api.h"

/* TODO: the textbook versions below overflow, truncate or go negative. */

uint32_t div_ceil_u32(uint32_t a, uint32_t b) { return (a + b - 1u) / b; }

uint32_t div_round_u32(uint32_t a, uint32_t b) { return (a + b / 2u) / b; }

int32_t div_floor_i32(int32_t a, int32_t b) { return a / b; }

uint32_t wrap_index(int32_t i, uint32_t n) {
    int32_t r = i % (int32_t)n;
    return (uint32_t)r;
}
