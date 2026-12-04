/*
 * Exercise 07 - core (20-30 min) - Convert a float to an integer safely
 *
 * A motor driver takes a speed command in RPM as a float from a higher-level planner and must
 * pass it to a timer peripheral as an int16_t. Converting a float to an integer type whose
 * range cannot hold the (truncated) value is undefined behaviour in C, not "wraps" or
 * "saturates". On x86, an out-of-range cvttss2si returns INT_MIN. On ARM, VCVT saturates. On a
 * NaN, anything can happen. A planner bug that sends 1e9 or NaN must not turn into a random
 * motor command.
 *
 *     typedef enum { CONV_OK, CONV_CLAMPED, CONV_NAN } conv_status_t;
 *
 *     // Round to nearest (halves away from zero), clamp to [INT16_MIN, INT16_MAX].
 *     // NaN gives 0 and CONV_NAN. Out of range gives the nearest limit and CONV_CLAMPED.
 *     conv_status_t float_to_i16(float in, int16_t *out);
 *
 * RULES
 *   - Never perform a conversion that is out of range (UBSan's float-cast-overflow check is on).
 *   - Use <math.h> (isnan, roundf) as you like.
 *   - Infinities clamp like any other out-of-range value.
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

typedef enum { CONV_OK, CONV_CLAMPED, CONV_NAN } conv_status_t;

/* ===================== YOUR CODE ===================== */

conv_status_t float_to_i16(float in, int16_t *out) {
    /* TODO: handle NaN, rounding and out-of-range values before converting.
     * This stub just truncates toward zero for in-range values. */
    if (in > -32768.0f && in < 32767.0f) {
        *out = (int16_t)in;
    } else {
        *out = 0;
    }
    return CONV_OK;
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

static int16_t conv(float in, conv_status_t expect_status) {
    int16_t v = 12345;
    conv_status_t s = float_to_i16(in, &v);
    check_eq((uintmax_t)s, (uintmax_t)expect_status, __LINE__);
    return v;
}

static void test_in_range_rounds_to_nearest(void) {
    check_eq((uintmax_t)conv(0.0f, CONV_OK), 0, __LINE__);
    check_eq((uintmax_t)conv(1.4f, CONV_OK), 1, __LINE__);
    check_eq((uintmax_t)conv(1.5f, CONV_OK), 2, __LINE__);
    check_eq((uintmax_t)conv(-1.5f, CONV_OK), (uintmax_t)((int16_t)-2), __LINE__);
    check_eq((uintmax_t)conv(-2.6f, CONV_OK), (uintmax_t)((int16_t)-3), __LINE__);
    check_eq((uintmax_t)conv(1500.2f, CONV_OK), 1500, __LINE__);
}

static void test_limits_are_exact(void) {
    check_eq((uintmax_t)conv(32767.0f, CONV_OK), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)conv(32767.4f, CONV_OK), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)conv(-32768.0f, CONV_OK), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)conv(-32768.4f, CONV_OK), (uintmax_t)INT16_MIN, __LINE__);
}

static void test_out_of_range_clamps(void) {
    check_eq((uintmax_t)conv(32767.6f, CONV_CLAMPED), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)conv(1e9f, CONV_CLAMPED), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)conv(-32768.6f, CONV_CLAMPED), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)conv(-1e30f, CONV_CLAMPED), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)conv(INFINITY, CONV_CLAMPED), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)conv(-INFINITY, CONV_CLAMPED), (uintmax_t)INT16_MIN, __LINE__);
}

static void test_nan_gives_zero(void) {
    check_eq((uintmax_t)conv(NAN, CONV_NAN), 0, __LINE__);
    check_eq((uintmax_t)conv(-NAN, CONV_NAN), 0, __LINE__);
}

int main(void) {
    run("in range rounds to nearest", test_in_range_rounds_to_nearest);
    run("limits are exact", test_limits_are_exact);
    run("out of range clamps", test_out_of_range_clamps);
    run("nan gives zero", test_nan_gives_zero);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Do every range check in floating point, before the cast. NaN compares false with everything,
 *    so check it first with isnan.
 *
 * 2. Round first, then compare: roundf(32767.4f) is 32767 (OK), roundf(32767.6f) is 32768 (clamp).
 *    Every int16_t value is exactly representable in a float, so the comparison against 32767.0f
 *    is exact.
 *
 * 3. For 32-bit targets the same function for int32_t is harder: (float)INT32_MAX rounds up to
 *    2^31, which is not representable in int32_t. Compare with >= 2147483648.0f instead of >
 *    INT32_MAX.
 */
