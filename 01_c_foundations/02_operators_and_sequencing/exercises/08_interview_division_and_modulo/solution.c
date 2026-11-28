#include "api.h"

uint32_t div_ceil_u32(uint32_t a, uint32_t b) {
    return a / b + (a % b != 0u); /* no a + b - 1, so no wrap */
}

uint32_t div_round_u32(uint32_t a, uint32_t b) {
    uint32_t q = a / b;
    uint32_t r = a % b;
    /* r >= ceil(b / 2) means the fraction r / b is at least one half. */
    return q + (r >= b - b / 2u);
}

int32_t div_floor_i32(int32_t a, int32_t b) {
    int32_t q = a / b; /* truncates toward zero */
    int32_t r = a % b; /* sign of a */
    if (r != 0 && ((r < 0) != (b < 0))) {
        q--; /* the exact quotient was negative and not whole: step down */
    }
    return q;
}

uint32_t wrap_index(int32_t i, uint32_t n) {
    if (i >= 0) {
        return (uint32_t)i % n;
    }
    uint32_t magnitude = 0u - (uint32_t)i; /* |i|, defined even for INT32_MIN */
    uint32_t m = magnitude % n;
    return m == 0u ? 0u : n - m;
}
