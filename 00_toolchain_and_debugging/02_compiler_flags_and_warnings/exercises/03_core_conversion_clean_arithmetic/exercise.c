/*
 * Exercise 03 - core (25-30 min) - Conversion-clean sensor arithmetic
 *
 * This repository compiles everything with -Wconversion -Wsign-conversion -Werror. The lazy way
 * to get code through is to sprinkle casts until the compiler goes quiet, which hides exactly
 * the bugs those warnings exist to find (exercise 04). The right way is to choose types and
 * operation order so every narrowing is provably safe, and to cast only at those points, with a
 * comment saying why.
 *
 *     // 12-bit ADC: round(raw * vref / 4095); raw > 4095 clamps to 4095
 *     uint16_t adc_to_mv(uint16_t raw, uint16_t vref_mv);
 *     // sum of bytes modulo 256
 *     uint8_t  checksum8(const uint8_t *p, size_t n);
 *     // round(a * b / 2^15), saturating
 *     int16_t  q15_mul(int16_t a, int16_t b);
 *     // ceil(ms * tick_hz / 1000), saturating at UINT32_MAX
 *     uint32_t ms_to_ticks(uint32_t ms, uint32_t tick_hz);
 *
 * RULES
 *   - Must compile under this repository's flags (it will, or the build fails).
 *   - No floating point.
 *   - Every cast you write must be one you can justify in a comment: the value provably fits.
 *   - Watch the edge cases: raw = 4095, vref = 65535; q15_mul(-32768, -32768) (the exact result
 *     is +1.0, which doesn't fit in Q15: saturate to 32767); ms = UINT32_MAX.
 *
 *   Expected complexity: O(1), O(n) for checksum8.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

uint16_t adc_to_mv(uint16_t raw, uint16_t vref_mv) {
    /* TODO */
    (void)raw;
    (void)vref_mv;
    return 0;
}

uint8_t checksum8(const uint8_t *p, size_t n) {
    /* TODO */
    (void)p;
    (void)n;
    return 0;
}

int16_t q15_mul(int16_t a, int16_t b) {
    /* TODO */
    (void)a;
    (void)b;
    return 0;
}

uint32_t ms_to_ticks(uint32_t ms, uint32_t tick_hz) {
    /* TODO */
    (void)ms;
    (void)tick_hz;
    return 0;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_adc_to_mv_rounds_and_clamps(void) {
    check_eq((uintmax_t)adc_to_mv(0, 3300), 0, __LINE__);
    check_eq((uintmax_t)adc_to_mv(4095, 3300), 3300, __LINE__);
    check_eq((uintmax_t)adc_to_mv(2048, 3300), 1650, __LINE__); /* 1650.40 */
    check_eq((uintmax_t)adc_to_mv(1, 3300), 1, __LINE__);       /* 0.806 rounds up */
    check_eq((uintmax_t)adc_to_mv(4095, 65535), 65535, __LINE__);
    check_eq((uintmax_t)adc_to_mv(5000, 3300), 3300, __LINE__); /* out of range clamps */
}

static void test_checksum8_wraps(void) {
    const uint8_t d[] = {0xFF, 0x02, 0x10};
    check_eq((uintmax_t)checksum8(d, 3), 0x11, __LINE__);
    check_eq((uintmax_t)checksum8(d, 0), 0, __LINE__);
    uint8_t big[1000];
    for (int i = 0; i < 1000; i++) {
        big[i] = 0xFF;
    }
    check_eq((uintmax_t)checksum8(big, 1000), (uintmax_t)((1000u * 255u) & 0xFFu), __LINE__);
}

static void test_q15_mul_rounds_and_saturates(void) {
    check_eq((uintmax_t)q15_mul(16384, 16384), 8192, __LINE__);           /* 0.5 * 0.5 = 0.25 */
    check_eq((uintmax_t)q15_mul(-16384, 16384), (uintmax_t)((int16_t)-8192), __LINE__);
    check_eq((uintmax_t)q15_mul(32767, 32767), 32766, __LINE__);
    check_eq((uintmax_t)q15_mul(-32768, 32767), (uintmax_t)((int16_t)-32767), __LINE__);
    check_eq((uintmax_t)q15_mul(-32768, -32768), 32767, __LINE__);        /* +1.0 saturates */
    check_eq((uintmax_t)q15_mul(3, 16384), 2, __LINE__);                  /* 1.5 rounds up */
    check_eq((uintmax_t)q15_mul(0, -32768), 0, __LINE__);
}

static void test_ms_to_ticks_ceiling_and_saturation(void) {
    check_eq((uintmax_t)ms_to_ticks(10, 1000), 10, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(1, 100), 1, __LINE__);   /* 0.1 tick rounds up to 1 */
    check_eq((uintmax_t)ms_to_ticks(25, 100), 3, __LINE__);  /* 2.5 -> 3 */
    check_eq((uintmax_t)ms_to_ticks(0, 1000), 0, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(UINT32_MAX, 1000), (uintmax_t)UINT32_MAX, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(UINT32_MAX, 32768), (uintmax_t)UINT32_MAX, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(4000000, 1000), 4000000, __LINE__);
}

int main(void) {
    run("adc to mv rounds and clamps", test_adc_to_mv_rounds_and_clamps);
    run("checksum8 wraps", test_checksum8_wraps);
    run("q15 mul rounds and saturates", test_q15_mul_rounds_and_saturates);
    run("ms to ticks ceiling and saturation", test_ms_to_ticks_ceiling_and_saturation);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. adc_to_mv: the product of two 16-bit values needs 32 bits. Compute in uint32_t, add half the
 *    divisor to round, divide, and then the result is at most 65535, so the cast back is safe.
 *
 * 2. q15_mul: compute (int32_t)a * b (it fits), add 1 << 14 to round, shift right by 15
 *    (arithmetic shift of a negative value is implementation-defined, but GCC and Clang shift
 *    arithmetically; or divide carefully), then clamp to [INT16_MIN, INT16_MAX] before narrowing.
 *
 * 3. ms_to_ticks: compute in uint64_t: (ms * hz + 999) / 1000, and compare with UINT32_MAX before
 *    converting back.
 */
