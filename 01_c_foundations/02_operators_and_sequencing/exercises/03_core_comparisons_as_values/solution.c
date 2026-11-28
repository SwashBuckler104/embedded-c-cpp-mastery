#include "api.h"

int sign_i32(int32_t x) { return (x > 0) - (x < 0); }

uint32_t abs_u32(int32_t x) {
    uint32_t u = (uint32_t)x; /* modulo 2^32: well defined */
    /* Negating an unsigned value is also modulo 2^32, so 0u - u == |x| for
     * negative x, including INT32_MIN (0x80000000 -> 0x80000000). */
    return x < 0 ? 0u - u : u;
}

int32_t clamp_i32(int32_t x, int32_t lo, int32_t hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

size_t count_in_range(const int16_t *v, size_t n, int16_t lo, int16_t hi) {
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        /* Each comparison is 0 or 1; & combines them without short-circuiting. */
        count += (size_t)((v[i] >= lo) & (v[i] <= hi));
    }
    return count;
}
