/*
 * Exercise 02 - warm-up (20 min) - Convert between float and fixed point safely
 *
 * Sensor drivers and control loops convert at the boundary: floats from configuration, fixed
 * point in the fast path. Every conversion must round (not truncate) and saturate (not
 * overflow, which is undefined for float-to-int).
 *
 *     int16_t float_to_q15(float x);     // round to nearest, saturate to [-1, 1 - 2^-15]; NaN -> 0
 *     float   q15_to_float(int16_t q);
 *     // Q16.16, same rules: saturate to [INT32_MIN, INT32_MAX] raw
 *     int32_t float_to_q16(float x);
 *     int32_t q15_to_q16(int16_t q);     // exact
 *     int16_t q16_to_q15(int32_t q);     // round to nearest (ties toward +infinity), saturate
 *
 * RULES
 *   - Never convert a float that's out of range or NaN to an integer type (UBSan checks
 *     float-cast-overflow).
 *   - q16_to_q15 drops one fraction bit: round by adding 1 before an arithmetic shift right by 1.
 *
 *   Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* EMB-EXTRA-FLAGS: -lm */

/* ===================== YOUR CODE ===================== */

/* TODO: these truncate and never saturate */
int16_t float_to_q15(float x) {
    (void)x;
    return 0;
}
float q15_to_float(int16_t q) { return (float)q / 32768.0f; }
int32_t float_to_q16(float x) {
    (void)x;
    return 0;
}
int32_t q15_to_q16(int16_t q) { return q; }
int16_t q16_to_q15(int32_t q) { return (int16_t)(q >> 16); }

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

static void test_float_to_q15_rounds_and_saturates(void) {
    check_eq((uintmax_t)float_to_q15(0.0f), 0, __LINE__);
    check_eq((uintmax_t)float_to_q15(0.5f), 16384, __LINE__);
    check_eq((uintmax_t)float_to_q15(-0.5f), (uintmax_t)((int16_t)-16384), __LINE__);
    check_eq((uintmax_t)float_to_q15(0.1f), 3277, __LINE__); /* 3276.8 rounds up */
    check_eq((uintmax_t)float_to_q15(1.0f), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)float_to_q15(-1.0f), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)float_to_q15(5.0f), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)float_to_q15(-1e30f), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)float_to_q15(NAN), 0, __LINE__);
    check(fabsf(q15_to_float(float_to_q15(0.3f)) - 0.3f) < 2e-5f, __LINE__);
}

static void test_float_to_q16(void) {
    check_eq((uintmax_t)float_to_q16(1.0f), 65536, __LINE__);
    check_eq((uintmax_t)float_to_q16(-2.75f), (uintmax_t)(-180224), __LINE__);
    check_eq((uintmax_t)float_to_q16(0.001f), 66, __LINE__); /* 65.536 rounds to 66 */
    check_eq((uintmax_t)float_to_q16(40000.0f), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)float_to_q16(-40000.0f), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)float_to_q16(INFINITY), (uintmax_t)INT32_MAX, __LINE__);
}

static void test_between_q_formats(void) {
    check_eq((uintmax_t)q15_to_q16(16384), 32768, __LINE__); /* 0.5 */
    check_eq((uintmax_t)q15_to_q16(INT16_MIN), (uintmax_t)(-65536), __LINE__);
    check_eq((uintmax_t)q16_to_q15(32768), 16384, __LINE__);
    check_eq((uintmax_t)q16_to_q15(32769), 16385, __LINE__); /* ties toward +inf */
    check_eq((uintmax_t)q16_to_q15(-32769), (uintmax_t)((int16_t)-16384), __LINE__);
    /* 1.0 doesn't fit in Q15 */
    check_eq((uintmax_t)q16_to_q15(65536), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)q16_to_q15(-65536), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)q16_to_q15(INT32_MAX), (uintmax_t)INT16_MAX, __LINE__);
}

int main(void) {
    run("float to q15 rounds and saturates", test_float_to_q15_rounds_and_saturates);
    run("float to q16", test_float_to_q16);
    run("between q formats", test_between_q_formats);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Scale, round with roundf (or lroundf), compare with the limits as floats, and only then cast.
 *
 * 2. 32768.0f * x for x = 1.0 is 32768, which is out of range: saturate to 32767.
 *
 * 3. Q15 to Q16.16 is (int32_t)q * 2, one more fraction bit. The other way is (q + 1) >> 1,
 *    saturated to the int16_t range.
 */
