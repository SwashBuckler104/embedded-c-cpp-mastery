/*
 * rounding_and_saturation.c - the three decisions every fixed-point
 * operation makes: how wide the intermediate is, how to round when dropping
 * fraction bits, and what to do on overflow (wrap is almost never right for
 * a signal: saturate).
 */
#include <stdint.h>

#include "emb_test.h"

static int16_t sat16(int32_t x) {
    return x > INT16_MAX ? INT16_MAX : (x < INT16_MIN ? INT16_MIN : (int16_t)x);
}

/* Q15 x Q15 -> Q15, rounded to nearest, saturated (-1 * -1 = +1 doesn't fit). */
static int16_t q15_mul(int16_t a, int16_t b) {
    int32_t p = (int32_t)a * b;          /* Q30, fits easily */
    return sat16((p + (1 << 14)) >> 15); /* add half an LSB, then drop 15 bits */
}

TEST(truncation_is_biased) {
    /* 0.4 * 0.4 = 0.16; truncating keeps rounding toward minus infinity. */
    int16_t x = 13107; /* 0.39999 */
    int32_t p = (int32_t)x * x;
    int16_t truncated = (int16_t)(p >> 15);
    int16_t rounded = q15_mul(x, x);
    CHECK_EQ(truncated, 5242);
    CHECK_EQ(rounded, 5243); /* 0.16 * 32768 = 5242.88 */
}

TEST(minus_one_squared_saturates) {
    CHECK_EQ(q15_mul(INT16_MIN, INT16_MIN), INT16_MAX); /* would wrap to -1.0 */
    CHECK_EQ(q15_mul(INT16_MIN, INT16_MAX), (int16_t)-32767);
}

TEST(accumulator_headroom_for_a_filter) {
    /* A 32-tap FIR sums 32 Q30 products: up to 32 * 2^30 = 2^35, beyond int32.
     * DSPs give the accumulator guard bits (40-bit accumulators on many DSPs;
     * 64-bit on Cortex-M4 via SMLALD). Here: an int64_t accumulator. */
    int64_t acc = 0;
    for (int i = 0; i < 32; i++) {
        acc += (int32_t)INT16_MAX * INT16_MAX;
    }
    CHECK(acc > INT32_MAX);
    int64_t scaled = (acc + (1 << 14)) >> 15; /* back to Q15, still in 64 bits */
    int16_t y = scaled > INT16_MAX ? INT16_MAX : (int16_t)scaled; /* saturate last */
    CHECK_EQ(y, INT16_MAX);
}
