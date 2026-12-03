/*
 * rounding_and_saturation.c - the three decisions in every fixed-point operation
 *
 * How wide the intermediate result is, how to round when dropping fraction
 * bits, and what to do on overflow. Wrapping is almost never right for a
 * signal: saturate instead.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g rounding_and_saturation.c -o rounding_and_saturation && ./rounding_and_saturation
 */
#include <stdint.h>
#include <stdio.h>

static int16_t sat16(int32_t x) {
    return x > INT16_MAX ? INT16_MAX : (x < INT16_MIN ? INT16_MIN : (int16_t)x);
}

/* Q15 x Q15 -> Q15, rounded to nearest, saturated (-1 * -1 = +1 doesn't fit). */
static int16_t q15_mul(int16_t a, int16_t b) {
    int32_t p = (int32_t)a * b;          /* Q30, fits easily */
    return sat16((p + (1 << 14)) >> 15); /* add half an LSB, then drop 15 bits */
}

int main(void) {
    printf("--- 1. Truncating is biased; rounding isn't ---\n");
    /* 0.4 * 0.4 = 0.16 = 5242.88 in Q15. Truncating always rounds down. */
    int16_t x = 13107; /* 0.39999 */
    int32_t p = (int32_t)x * x;
    printf("0.4 * 0.4 truncated = %d, rounded = %d   (exact: 5242.88)\n", (int)(int16_t)(p >> 15),
           q15_mul(x, x));

    printf("\n--- 2. -1 * -1 = +1 doesn't fit in Q15: saturate ---\n");
    printf("q15_mul(-1.0, -1.0)      = %d   (saturated; it would wrap to -32768, i.e. -1.0)\n",
           q15_mul(INT16_MIN, INT16_MIN));
    printf("q15_mul(-1.0, 0.99997)   = %d\n", q15_mul(INT16_MIN, INT16_MAX));

    printf("\n--- 3. Headroom in a filter's accumulator ---\n");
    /* A 32-tap FIR sums 32 Q30 products: up to 32 * 2^30 = 2^35, more than int32_t
     * holds. DSPs give the accumulator guard bits (40-bit accumulators, or 64 bits
     * on Cortex-M4 with SMLALD). Here: an int64_t accumulator. */
    int64_t acc = 0;
    for (int i = 0; i < 32; i++) {
        acc += (int32_t)INT16_MAX * INT16_MAX;
    }
    printf("sum of 32 products = %lld   (> INT32_MAX = %d)\n", (long long)acc, INT32_MAX);
    int64_t scaled = (acc + (1 << 14)) >> 15;                     /* back to Q15, still 64 bits */
    int16_t y = scaled > INT16_MAX ? INT16_MAX : (int16_t)scaled; /* saturate last */
    printf("back to Q15 and saturated: %d\n", y);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Truncating is biased; rounding isn't ---
 *   0.4 * 0.4 truncated = 5242, rounded = 5243   (exact: 5242.88)
 *
 *   --- 2. -1 * -1 = +1 doesn't fit in Q15: saturate ---
 *   q15_mul(-1.0, -1.0)      = 32767   (saturated; it would wrap to -32768, i.e. -1.0)
 *   q15_mul(-1.0, 0.99997)   = -32767
 *
 *   --- 3. Headroom in a filter's accumulator ---
 *   sum of 32 products = 34357641248   (> INT32_MAX = 2147483647)
 *   back to Q15 and saturated: 32767
 */
