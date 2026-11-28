#ifndef UTIL_H
#define UTIL_H
#include <stdint.h>

#define BIT(n) (1u << (n))
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
/* Single expressions: safe as a statement, and reg is evaluated once. */
#define SET_BITS(reg, m) ((reg) |= (m))
#define CLEAR_BITS(reg, m) ((reg) &= ~(m))
/* x is evaluated three times: the argument must not have side effects. */
#define IS_POW2(x) ((x) != 0 && ((x) & ((x) - 1)) == 0)
/* a must be a power of two; each argument appears... x once, a twice. */
#define ROUND_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))

static inline uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

#endif
