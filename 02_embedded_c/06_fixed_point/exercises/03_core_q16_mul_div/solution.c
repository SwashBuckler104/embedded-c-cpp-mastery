/*
 * Solution 03 - Q16.16 multiply and divide
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

#define Q16(x) ((int32_t)((x) * 65536.0))

/* ===================== SOLUTION ===================== */

static int32_t sat32(int64_t x) {
    return x > INT32_MAX ? INT32_MAX : (x < INT32_MIN ? INT32_MIN : (int32_t)x);
}

int32_t q16_mul(int32_t a, int32_t b) {
    int64_t p = (int64_t)a * b; /* 32 fraction bits; |p| < 2^62 */
    /* Arithmetic right shift of a negative value: implementation-defined in C,
     * arithmetic on GCC and Clang. Adding half an LSB first rounds to nearest
     * with ties toward +infinity. */
    return sat32((p + 0x8000) >> 16);
}

int32_t q16_div(int32_t a, int32_t b) {
    if (b == 0) {
        return a > 0 ? INT32_MAX : (a < 0 ? INT32_MIN : 0);
    }
    int64_t n = (int64_t)a * 65536; /* keep 16 fraction bits in the quotient */
    int64_t d = b;
    int negative = (n < 0) != (d < 0);
    uint64_t un = n < 0 ? (uint64_t)0 - (uint64_t)n : (uint64_t)n;
    uint64_t ud = d < 0 ? (uint64_t)0 - (uint64_t)d : (uint64_t)d;
    uint64_t q = (un + ud / 2u) / ud; /* round half away from zero, on magnitudes */
    if (negative) {
        return q > (uint64_t)INT32_MAX + 1u ? INT32_MIN : (int32_t)(0 - (int64_t)q);
    }
    return q > (uint64_t)INT32_MAX ? INT32_MAX : (int32_t)q;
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
