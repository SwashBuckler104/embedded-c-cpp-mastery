/*
 * Solution 05 - Find the bug: the filter that is half as loud
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

/* Bugs were: the product (30 fraction bits) was shifted by 16 instead of 15,
 * halving every result; and the difference x - y (range +-2.0) was squeezed
 * into int16_t, wrapping for large swings. Shift by 15 with rounding, keep the
 * difference in 32 bits, and saturate whenever narrowing back to Q15. */

static int16_t sat16(int32_t v) {
    return v > INT16_MAX ? INT16_MAX : (v < INT16_MIN ? INT16_MIN : (int16_t)v);
}

int16_t q15_mul(int16_t a, int16_t b) {
    int32_t p = (int32_t)a * b;
    return sat16((p + (1 << 14)) >> 15); /* -1 * -1 saturates to 0x7FFF */
}

int16_t lowpass_q15(int16_t *state, int16_t x, int16_t alpha) {
    int32_t diff = (int32_t)x - *state;                      /* Q15, range +-2.0 */
    int32_t step = ((int32_t)alpha * diff + (1 << 14)) >> 15; /* still fits in 32 bits */
    *state = sat16((int32_t)*state + step);
    return *state;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void test_q15_multiply(void) {
    check_eq((uintmax_t)q15_mul(16384, 16384), 8192, __LINE__);           /* 0.5 * 0.5 */
    check_eq((uintmax_t)q15_mul(32767, 16384), 16384, __LINE__);          /* ~1.0 * 0.5 */
    check_eq((uintmax_t)q15_mul(-16384, 16384), (uintmax_t)((int16_t)-8192), __LINE__);
    /* +1.0 saturates */
    check_eq((uintmax_t)q15_mul(INT16_MIN, INT16_MIN), (uintmax_t)INT16_MAX, __LINE__);
}

static void test_alpha_one_follows_the_input(void) {
    int16_t y = 0;
    for (int i = 0; i < 5; i++) {
        lowpass_q15(&y, 20000, 0x7FFF);
    }
    check(y >= 19998 && y <= 20000, __LINE__);
}

static void test_settles_to_the_input(void) {
    int16_t y = 0;
    for (int i = 0; i < 200; i++) {
        lowpass_q15(&y, 10000, 4096); /* alpha = 0.125 */
    }
    check(y >= 9990 && y <= 10000, __LINE__);
}

static void test_full_scale_swings_dont_wrap(void) {
    int16_t y = 30000;
    int16_t out = lowpass_q15(&y, -30000, 0x7FFF); /* difference -60000 */
    check(out < -29000, __LINE__);
    y = -32768;
    out = lowpass_q15(&y, 32767, 0x4000);
    check(out > -10 && out < 10, __LINE__); /* halfway between the extremes */
}

int main(void) {
    run("q15 multiply", test_q15_multiply);
    run("alpha one follows the input", test_alpha_one_follows_the_input);
    run("settles to the input", test_settles_to_the_input);
    run("full scale swings dont wrap", test_full_scale_swings_dont_wrap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
