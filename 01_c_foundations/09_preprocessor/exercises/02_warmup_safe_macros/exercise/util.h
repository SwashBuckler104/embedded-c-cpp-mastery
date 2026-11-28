#ifndef UTIL_H
#define UTIL_H
#include <stdint.h>

/* TODO: fix every one of these. Each is wrong in at least one way. */
#define BIT(n) 1u << n
#define ARRAY_LEN(a) sizeof(a) / sizeof(a[0])
#define SET_BITS(reg, m) reg = reg | m
#define CLEAR_BITS(reg, m) reg = reg & ~m
#define IS_POW2(x) x & (x - 1) == 0
#define ROUND_UP(x, a) x + a - 1 & ~(a - 1)

static inline uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi) {
    /* TODO */
    (void)lo;
    (void)hi;
    return v;
}

#endif
