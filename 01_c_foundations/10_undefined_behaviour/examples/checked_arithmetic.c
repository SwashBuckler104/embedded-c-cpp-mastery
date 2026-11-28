/*
 * checked_arithmetic.c - the defined-behaviour way to deal with overflow:
 * test BEFORE the operation, or use the GCC/Clang overflow builtins (which
 * compile to an add plus a check of the CPU's overflow flag).
 */
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

/* Pre-condition test: never performs an overflowing operation. */
static bool add_checked(int32_t a, int32_t b, int32_t *out) {
    if ((b > 0 && a > INT32_MAX - b) || (b < 0 && a < INT32_MIN - b)) {
        return false;
    }
    *out = a + b;
    return true;
}

/* Saturating add, common in DSP/control code (clamp instead of wrap). */
static int16_t add_sat16(int16_t a, int16_t b) {
    const int32_t s = (int32_t)a + (int32_t)b; /* widen first: cannot overflow */
    if (s > INT16_MAX) {
        return INT16_MAX;
    }
    if (s < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)s;
}

TEST(precondition_check) {
    int32_t r = 0;
    CHECK(add_checked(1, 2, &r) && r == 3);
    CHECK(!add_checked(INT32_MAX, 1, &r));
    CHECK(!add_checked(INT32_MIN, -1, &r));
    CHECK(add_checked(INT32_MIN, INT32_MAX, &r) && r == -1);
}

TEST(builtin_overflow) {
    int32_t r = 0;
    CHECK(!__builtin_add_overflow(100, 200, &r) && r == 300);
    CHECK(__builtin_add_overflow(INT32_MAX, 1, &r));   /* reports, no UB */
    CHECK(__builtin_mul_overflow(65536, 65536, &r));
}

TEST(saturating) {
    CHECK_EQ(add_sat16(30000, 10000), INT16_MAX);
    CHECK_EQ(add_sat16(-30000, -10000), INT16_MIN);
    CHECK_EQ(add_sat16(-5, 3), -2);
}

TEST(unsigned_wrap_is_defined) {
    /* Tick arithmetic relies on this: elapsed time survives counter wrap. */
    const uint32_t start = 0xFFFFFFF0u;
    const uint32_t now = 0x00000010u; /* counter wrapped */
    CHECK_EQ(now - start, 0x20u);
}
