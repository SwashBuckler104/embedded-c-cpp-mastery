/*
 * Solution 08 - Integer division and modulo done right
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint32_t div_ceil_u32(uint32_t a, uint32_t b) {
    return a / b + (a % b != 0u); /* no a + b - 1, so no wrap */
}

uint32_t div_round_u32(uint32_t a, uint32_t b) {
    uint32_t q = a / b;
    uint32_t r = a % b;
    /* r >= ceil(b / 2) means the fraction r / b is at least one half. */
    return q + (r >= b - b / 2u);
}

int32_t div_floor_i32(int32_t a, int32_t b) {
    int32_t q = a / b; /* truncates toward zero */
    int32_t r = a % b; /* sign of a */
    if (r != 0 && ((r < 0) != (b < 0))) {
        q--; /* the exact quotient was negative and not whole: step down */
    }
    return q;
}

uint32_t wrap_index(int32_t i, uint32_t n) {
    if (i >= 0) {
        return (uint32_t)i % n;
    }
    uint32_t magnitude = 0u - (uint32_t)i; /* |i|, defined even for INT32_MIN */
    uint32_t m = magnitude % n;
    return m == 0u ? 0u : n - m;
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

static void test_div_ceil(void) {
    check_eq((uintmax_t)div_ceil_u32(0, 64), 0, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(1, 64), 1, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(64, 64), 1, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(65, 64), 2, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(UINT32_MAX, 2), 2147483648u, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(UINT32_MAX, UINT32_MAX), 1, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(UINT32_MAX - 1, UINT32_MAX), 1, __LINE__);
}

static void test_div_round(void) {
    check_eq((uintmax_t)div_round_u32(7, 2), 4, __LINE__);  /* 3.5 rounds up */
    check_eq((uintmax_t)div_round_u32(5, 3), 2, __LINE__);  /* 1.67 */
    check_eq((uintmax_t)div_round_u32(4, 3), 1, __LINE__);  /* 1.33 */
    check_eq((uintmax_t)div_round_u32(10, 4), 3, __LINE__); /* 2.5 */
    check_eq((uintmax_t)div_round_u32(9, 4), 2, __LINE__);  /* 2.25 */
    check_eq((uintmax_t)div_round_u32(UINT32_MAX, UINT32_MAX), 1, __LINE__);
    check_eq((uintmax_t)div_round_u32(UINT32_MAX, 2), 2147483648u, __LINE__);   /* x.5 rounds up */
    check_eq((uintmax_t)div_round_u32(UINT32_MAX - 1, UINT32_MAX), 1, __LINE__); /* 0.99999 */
    check_eq((uintmax_t)div_round_u32(2147483647u, UINT32_MAX), 0, __LINE__); /* under a half */
    check_eq((uintmax_t)div_round_u32(2147483648u, UINT32_MAX), 1, __LINE__); /* over a half */
}

static void test_div_floor(void) {
    check_eq((uintmax_t)div_floor_i32(7, 2), 3, __LINE__);
    check_eq((uintmax_t)div_floor_i32(-7, 2), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)div_floor_i32(7, -2), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)div_floor_i32(-7, -2), 3, __LINE__);
    check_eq((uintmax_t)div_floor_i32(-8, 2), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)div_floor_i32(INT32_MIN, 1), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)div_floor_i32(INT32_MIN, 2), (uintmax_t)(-1073741824), __LINE__);
    check_eq((uintmax_t)div_floor_i32(INT32_MAX, -2), (uintmax_t)(-1073741824), __LINE__);
    check_eq((uintmax_t)div_floor_i32(-1, INT32_MAX), (uintmax_t)(-1), __LINE__);
}

static void test_wrap_index_always_in_range(void) {
    check_eq((uintmax_t)wrap_index(0, 8), 0, __LINE__);
    check_eq((uintmax_t)wrap_index(9, 8), 1, __LINE__);
    check_eq((uintmax_t)wrap_index(-1, 8), 7, __LINE__);
    check_eq((uintmax_t)wrap_index(-3, 8), 5, __LINE__);
    check_eq((uintmax_t)wrap_index(-8, 8), 0, __LINE__);
    check_eq((uintmax_t)wrap_index(-9, 8), 7, __LINE__);
    check_eq((uintmax_t)wrap_index(-7, 3), 2, __LINE__);
    check_eq((uintmax_t)wrap_index(INT32_MIN, 8), 0, __LINE__);
    /* -2147483648 = -715827883 * 3 + 1 */
    check_eq((uintmax_t)wrap_index(INT32_MIN, 3), 1, __LINE__);
    check_eq((uintmax_t)wrap_index(INT32_MAX, 3), 1, __LINE__);
    check_eq((uintmax_t)wrap_index(-5, UINT32_MAX), (uintmax_t)(UINT32_MAX - 5), __LINE__);
    check_eq((uintmax_t)wrap_index(123, 1), 0, __LINE__);
}

int main(void) {
    run("div ceil", test_div_ceil);
    run("div round", test_div_round);
    run("div floor", test_div_floor);
    run("wrap index always in range", test_wrap_index_always_in_range);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
