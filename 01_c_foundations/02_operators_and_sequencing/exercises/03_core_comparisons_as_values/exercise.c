/*
 * Exercise 03 - core (20-30 min) - Comparisons as values: sign, abs, clamp, count
 *
 * In C, a comparison is an int expression worth exactly 0 or 1. That makes small branchless
 * helpers possible, which matters in DSP inner loops and in constant-time code where a
 * data-dependent branch is a timing leak. Implement:
 *
 *     // -1, 0 or +1
 *     int      sign_i32(int32_t x);
 *     // |x| as unsigned: defined for INT32_MIN too
 *     uint32_t abs_u32(int32_t x);
 *     // x limited to [lo, hi]; lo <= hi
 *     int32_t  clamp_i32(int32_t x, int32_t lo, int32_t hi);
 *     // how many v[i] satisfy lo <= v[i] <= hi
 *     size_t   count_in_range(const int16_t *v, size_t n, int16_t lo, int16_t hi);
 *
 * RULES
 *   - sign_i32 and count_in_range must not contain an if, ?:, && or ||: use comparison results as
 *     numbers.
 *   - abs_u32(INT32_MIN) must return 2147483648 without undefined behaviour (-INT32_MIN
 *     overflows).
 *   - clamp_i32 may use any style.
 *
 *   Expected complexity: O(1) each, O(n) for count_in_range.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

int sign_i32(int32_t x) {
    /* TODO */
    (void)x;
    return 0;
}

uint32_t abs_u32(int32_t x) {
    /* TODO: this dodges the -INT32_MIN overflow but is off by one. Fix it. */
    return x < 0 ? (uint32_t)(-(x + 1)) : (uint32_t)x;
}

int32_t clamp_i32(int32_t x, int32_t lo, int32_t hi) {
    /* TODO */
    (void)lo;
    (void)hi;
    return x;
}

size_t count_in_range(const int16_t *v, size_t n, int16_t lo, int16_t hi) {
    /* TODO */
    (void)v;
    (void)n;
    (void)lo;
    (void)hi;
    return 0;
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

static void test_sign(void) {
    check_eq((uintmax_t)sign_i32(0), 0, __LINE__);
    check_eq((uintmax_t)sign_i32(42), 1, __LINE__);
    check_eq((uintmax_t)sign_i32(-42), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)sign_i32(INT32_MAX), 1, __LINE__);
    check_eq((uintmax_t)sign_i32(INT32_MIN), (uintmax_t)(-1), __LINE__);
}

static void test_abs_including_int32_min(void) {
    check_eq((uintmax_t)abs_u32(0), 0, __LINE__);
    check_eq((uintmax_t)abs_u32(5), 5, __LINE__);
    check_eq((uintmax_t)abs_u32(-5), 5, __LINE__);
    check_eq((uintmax_t)abs_u32(INT32_MAX), 2147483647u, __LINE__);
    check_eq((uintmax_t)abs_u32(-INT32_MAX), 2147483647u, __LINE__);
    check_eq((uintmax_t)abs_u32(INT32_MIN), 2147483648u, __LINE__);
}

static void test_clamp(void) {
    check_eq((uintmax_t)clamp_i32(5, 0, 10), 5, __LINE__);
    check_eq((uintmax_t)clamp_i32(-5, 0, 10), 0, __LINE__);
    check_eq((uintmax_t)clamp_i32(15, 0, 10), 10, __LINE__);
    check_eq((uintmax_t)clamp_i32(INT32_MIN, -100, 100), (uintmax_t)(-100), __LINE__);
    check_eq((uintmax_t)clamp_i32(7, 7, 7), 7, __LINE__);
}

static void test_count_in_range_inclusive(void) {
    const int16_t v[] = {-300, -100, 0, 99, 100, 101, 2000, INT16_MIN, INT16_MAX};
    check_eq((uintmax_t)count_in_range(v, 9, -100, 100), 4, __LINE__);
    check_eq((uintmax_t)count_in_range(v, 9, INT16_MIN, INT16_MAX), 9, __LINE__);
    check_eq((uintmax_t)count_in_range(v, 9, 101, 101), 1, __LINE__);
    check_eq((uintmax_t)count_in_range(v, 0, -100, 100), 0, __LINE__);
}

int main(void) {
    run("sign", test_sign);
    run("abs including int32 min", test_abs_including_int32_min);
    run("clamp", test_clamp);
    run("count in range inclusive", test_count_in_range_inclusive);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. (x > 0) - (x < 0) is the sign.
 *
 * 2. Convert first, then negate in unsigned arithmetic: 0u - (uint32_t)x is defined for every
 *    value, and for negative x it equals |x|.
 *
 * 3. count += (v[i] >= lo) & (v[i] <= hi); Use &, not &&: both sides are already 0 or 1, and &
 *    evaluates both without a branch.
 */
