/*
 * Solution 03 - Comparisons as values: sign, abs, clamp, count
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

int sign_i32(int32_t x) { return (x > 0) - (x < 0); }

uint32_t abs_u32(int32_t x) {
    uint32_t u = (uint32_t)x; /* modulo 2^32: well defined */
    /* Negating an unsigned value is also modulo 2^32, so 0u - u == |x| for
     * negative x, including INT32_MIN (0x80000000 -> 0x80000000). */
    return x < 0 ? 0u - u : u;
}

int32_t clamp_i32(int32_t x, int32_t lo, int32_t hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

size_t count_in_range(const int16_t *v, size_t n, int16_t lo, int16_t hi) {
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        /* Each comparison is 0 or 1; & combines them without short-circuiting. */
        count += (size_t)((v[i] >= lo) & (v[i] <= hi));
    }
    return count;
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
