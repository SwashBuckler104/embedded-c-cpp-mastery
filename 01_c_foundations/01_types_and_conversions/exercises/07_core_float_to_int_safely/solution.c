/*
 * Solution 07 - Convert a float to an integer safely
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution -lm && ./solution
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* EMB-EXTRA-FLAGS: -lm */

typedef enum { CONV_OK, CONV_CLAMPED, CONV_NAN } conv_status_t;

/* ===================== SOLUTION ===================== */

conv_status_t float_to_i16(float in, int16_t *out) {
    if (isnan(in)) {
        *out = 0;
        return CONV_NAN;
    }
    float r = roundf(in); /* halves away from zero; infinities stay infinite */
    if (r > (float)INT16_MAX) {
        *out = INT16_MAX;
        return CONV_CLAMPED;
    }
    if (r < (float)INT16_MIN) {
        *out = INT16_MIN;
        return CONV_CLAMPED;
    }
    *out = (int16_t)r; /* in range, so the conversion is defined */
    return CONV_OK;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
