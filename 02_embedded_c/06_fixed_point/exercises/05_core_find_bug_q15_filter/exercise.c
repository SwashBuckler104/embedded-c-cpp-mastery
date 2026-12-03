/*
 * Exercise 05 - core (15 min) - Find the bug: the filter that is half as loud
 *
 * An audio-rate first-order low-pass filter in Q15, as used for smoothing a current-sense
 * signal:
 *
 *     int16_t q15_mul(int16_t a, int16_t b);                  // Q15 x Q15 -> Q15
 *     int16_t lowpass_q15(int16_t *state, int16_t x, int16_t alpha);   // y += alpha * (x - y)
 *
 * With alpha = 1.0 (well, 0x7FFF) the output should follow the input almost exactly. It settles
 * at about half the input. And when the input swings fully negative, the output occasionally
 * flips to a large positive value. Find both bugs in exercise.c.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

int16_t q15_mul(int16_t a, int16_t b) { return (int16_t)(((int32_t)a * b) >> 16); }

int16_t lowpass_q15(int16_t *state, int16_t x, int16_t alpha) {
    int16_t diff = (int16_t)(x - *state);
    *state = (int16_t)(*state + q15_mul(alpha, diff));
    return *state;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. A Q15 x Q15 product has 30 fraction bits. How far must it be shifted to get back to 15?
 *
 * 2. -1.0 * -1.0 = +1.0, which doesn't fit in Q15. And x - y for two Q15 values can be as large as
 *    ±2.0: it needs 17 bits before it's scaled.
 *
 * 3. Shift by 15 (with rounding), compute the difference in int32_t, and saturate every result
 *    that is narrowed back to int16_t.
 */
