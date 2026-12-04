/*
 * Solution 02 - Convert between float and fixed point safely
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution -lm && ./solution
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* EMB-EXTRA-FLAGS: -lm */

/* ===================== SOLUTION ===================== */

int16_t float_to_q15(float x) {
    if (isnan(x)) {
        return 0;
    }
    float r = roundf(x * 32768.0f);
    if (r >= 32767.0f) {
        return INT16_MAX;
    }
    if (r <= -32768.0f) {
        return INT16_MIN;
    }
    return (int16_t)r;
}

float q15_to_float(int16_t q) { return (float)q / 32768.0f; }

int32_t float_to_q16(float x) {
    if (isnan(x)) {
        return 0;
    }
    float r = roundf(x * 65536.0f);
    /* 2^31 is exactly representable as a float; INT32_MAX is not. */
    if (r >= 2147483648.0f) {
        return INT32_MAX;
    }
    if (r <= -2147483648.0f) {
        return INT32_MIN;
    }
    return (int32_t)r;
}

int32_t q15_to_q16(int16_t q) { return (int32_t)q * 2; }

int16_t q16_to_q15(int32_t q) {
    int64_t r = ((int64_t)q + 1) >> 1; /* drop one fraction bit, ties toward +inf */
    if (r > INT16_MAX) {
        return INT16_MAX;
    }
    if (r < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)r;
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
