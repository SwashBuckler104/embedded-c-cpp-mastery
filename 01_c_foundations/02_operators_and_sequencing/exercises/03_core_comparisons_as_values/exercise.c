#include "api.h"

int sign_i32(int32_t x) {
    /* TODO */
    (void)x;
    return 0;
}

uint32_t abs_u32(int32_t x) {
    /* TODO: this dodges the -INT32_MIN overflow but is off by one. Fix it. */
    return x < 0 ? (uint32_t)(-(x + 1)) : (uint32_t)x;
}

int32_t clamp_i32(int32_t x, int32_t lo, int32_t hi) {
    /* TODO */
    (void)lo;
    (void)hi;
    return x;
}

size_t count_in_range(const int16_t *v, size_t n, int16_t lo, int16_t hi) {
    /* TODO */
    (void)v;
    (void)n;
    (void)lo;
    (void)hi;
    return 0;
}
