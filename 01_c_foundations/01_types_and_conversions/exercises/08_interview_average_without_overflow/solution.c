/*
 * Solution 08 - Average two integers without overflow
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint32_t avg_u32(uint32_t a, uint32_t b) {
    /* a + b == 2 * (a & b) + (a ^ b): shared bits count twice, differing bits once. */
    return (a & b) + ((a ^ b) >> 1);
}

size_t midpoint(size_t lo, size_t hi) {
    return lo + (hi - lo) / 2u; /* hi - lo can't wrap because lo <= hi */
}

int32_t avg_i32(int32_t a, int32_t b) {
    if ((a < 0) != (b < 0)) {
        return (a + b) / 2; /* opposite signs: the sum is between a and b, no overflow */
    }
    /* Same sign: halve first, then add back the two lost halves. a % 2 and
     * b % 2 have the sign of their operand, so the correction is 0 or +-1. */
    return a / 2 + b / 2 + (a % 2 + b % 2) / 2;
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

static void test_avg_u32_small_and_large(void) {
    check_eq((uintmax_t)avg_u32(2, 4), 3, __LINE__);
    check_eq((uintmax_t)avg_u32(3, 4), 3, __LINE__);
    check_eq((uintmax_t)avg_u32(4, 3), 3, __LINE__);
    check_eq((uintmax_t)avg_u32(UINT32_MAX, UINT32_MAX), (uintmax_t)UINT32_MAX, __LINE__);
    check_eq((uintmax_t)avg_u32(UINT32_MAX, UINT32_MAX - 1), (uintmax_t)(UINT32_MAX - 1), __LINE__);
    check_eq((uintmax_t)avg_u32(UINT32_MAX, 0), (uintmax_t)(UINT32_MAX / 2), __LINE__);
    check_eq((uintmax_t)avg_u32(0x80000000u, 0x80000002u), 0x80000001u, __LINE__);
}

static void test_midpoint_never_overflows(void) {
    check_eq((uintmax_t)midpoint(0, 10), 5, __LINE__);
    check_eq((uintmax_t)midpoint(3, 4), 3, __LINE__);
    check_eq((uintmax_t)midpoint(7, 7), 7, __LINE__);
    check_eq((uintmax_t)midpoint(SIZE_MAX - 2, SIZE_MAX), (uintmax_t)(SIZE_MAX - 1), __LINE__);
    const size_t want = SIZE_MAX / 2 + SIZE_MAX / 4 + 1;
    check_eq((uintmax_t)midpoint(SIZE_MAX / 2, SIZE_MAX), (uintmax_t)want, __LINE__);
}

static void test_avg_i32_truncates_toward_zero(void) {
    check_eq((uintmax_t)avg_i32(3, 4), 3, __LINE__);
    check_eq((uintmax_t)avg_i32(-3, -4), (uintmax_t)(-3), __LINE__);
    check_eq((uintmax_t)avg_i32(-3, -5), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)avg_i32(3, -4), 0, __LINE__);  /* -0.5 truncates to 0 */
    check_eq((uintmax_t)avg_i32(-7, 2), (uintmax_t)(-2), __LINE__); /* -2.5 truncates to -2 */
    check_eq((uintmax_t)avg_i32(0, 0), 0, __LINE__);
}

static void test_avg_i32_extremes(void) {
    check_eq((uintmax_t)avg_i32(INT32_MAX, INT32_MAX), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MAX, INT32_MAX - 1), (uintmax_t)(INT32_MAX - 1), __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MIN, INT32_MIN), (uintmax_t)INT32_MIN, __LINE__);
    /* -2^31 + 0.5 truncates toward zero, so up */
    check_eq((uintmax_t)avg_i32(INT32_MIN, INT32_MIN + 1), (uintmax_t)(INT32_MIN + 1), __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MIN, INT32_MAX), 0, __LINE__);                 /* -0.5 */
    check_eq((uintmax_t)avg_i32(2000000000, 2000000001), 2000000000, __LINE__);
}

int main(void) {
    run("avg u32 small and large", test_avg_u32_small_and_large);
    run("midpoint never overflows", test_midpoint_never_overflows);
    run("avg i32 truncates toward zero", test_avg_i32_truncates_toward_zero);
    run("avg i32 extremes", test_avg_i32_extremes);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
