/*
 * Exercise 03 - core (25 min) - Q16.16 multiply and divide
 *
 * Q16.16 (int32_t, 16 fraction bits) is a common format for control code on MCUs without an
 * FPU: range ±32768 with a resolution of 1.5e-5. Write its two non-trivial operations:
 *
 *     // a * b, rounded to nearest (ties toward +inf), saturated
 *     int32_t q16_mul(int32_t a, int32_t b);
 *     // a / b, rounded to nearest (ties away from zero), saturated;
 *     int32_t q16_div(int32_t a, int32_t b);
 *                                              // b == 0 saturates with the sign of a (0 / 0 -> 0)
 *
 * RULES
 *   - Use a 64-bit intermediate. No floating point.
 *   - Saturate to [INT32_MIN, INT32_MAX] raw. Never overflow.
 *   - Right shifts of negative values are implementation-defined in C (GCC and Clang shift
 *     arithmetically). You may rely on that, but say so in a comment.
 *
 *   Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

#define Q16(x) ((int32_t)((x) * 65536.0))

/* ===================== YOUR CODE ===================== */

int32_t q16_mul(int32_t a, int32_t b) {
    /* TODO: overflows in 32 bits and truncates */
    return (int32_t)((uint32_t)a * (uint32_t)b >> 16);
}

int32_t q16_div(int32_t a, int32_t b) {
    /* TODO */
    (void)b;
    return a;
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

static void test_multiply(void) {
    check_eq((uintmax_t)q16_mul(Q16(1.5), Q16(2.25)), (uintmax_t)Q16(3.375), __LINE__);
    check_eq((uintmax_t)q16_mul(Q16(-1.5), Q16(2.25)), (uintmax_t)Q16(-3.375), __LINE__);
    check_eq((uintmax_t)q16_mul(Q16(0.5), Q16(0.5)), (uintmax_t)Q16(0.25), __LINE__);
    check_eq((uintmax_t)q16_mul(3, 0x8000), 2, __LINE__);      /* 1.5 LSB rounds up to 2 */
    /* -1.5 LSB: ties toward +inf */
    check_eq((uintmax_t)q16_mul(-3, 0x8000), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)q16_mul(1, 1), 0, __LINE__);           /* 2^-32 rounds to 0 */
}

static void test_multiply_saturates(void) {
    /* 90000 doesn't fit */
    check_eq((uintmax_t)q16_mul(Q16(300.0), Q16(300.0)), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)q16_mul(Q16(-300.0), Q16(300.0)), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)q16_mul(INT32_MIN, INT32_MIN), (uintmax_t)INT32_MAX, __LINE__);
}

static void test_divide(void) {
    check_eq((uintmax_t)q16_div(Q16(3.375), Q16(1.5)), (uintmax_t)Q16(2.25), __LINE__);
    check_eq((uintmax_t)q16_div(Q16(1.0), Q16(3.0)), 21845, __LINE__); /* 21845.33 */
    check_eq((uintmax_t)q16_div(Q16(2.0), Q16(3.0)), 43691, __LINE__); /* 43690.67 rounds up */
    /* away from zero */
    check_eq((uintmax_t)q16_div(Q16(-2.0), Q16(3.0)), (uintmax_t)(-43691), __LINE__);
    check_eq((uintmax_t)q16_div(Q16(-1.0), Q16(-4.0)), (uintmax_t)Q16(0.25), __LINE__);
    check_eq((uintmax_t)q16_div(1, 2), 32768, __LINE__); /* 2^-16 / 2^-15 = 0.5 */
}

static void test_divide_edge_cases(void) {
    /* 1e6 doesn't fit */
    check_eq((uintmax_t)q16_div(Q16(1000.0), Q16(0.001)), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)q16_div(Q16(-1000.0), Q16(0.001)), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)q16_div(Q16(5.0), 0), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)q16_div(Q16(-5.0), 0), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)q16_div(0, 0), 0, __LINE__);
    check_eq((uintmax_t)q16_div(INT32_MIN, Q16(1.0)), (uintmax_t)INT32_MIN, __LINE__);
}

int main(void) {
    run("multiply", test_multiply);
    run("multiply saturates", test_multiply_saturates);
    run("divide", test_divide);
    run("divide edge cases", test_divide_edge_cases);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Multiply: p = (int64_t)a * b has 32 fraction bits. (p + 0x8000) >> 16 rounds to nearest.
 *
 * 2. Divide: scale the dividend first, n = (int64_t)a << 16 (or * 65536), then divide by b. To
 *    round away from zero, add |b| / 2 to |n| before dividing magnitudes, then restore the sign.
 *
 * 3. Saturate the 64-bit result before narrowing: compare with INT32_MAX and INT32_MIN.
 */
