/*
 * Solution 03 - Find the bug: averaging two readings
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

int32_t avg_i32(int32_t a, int32_t b) {
    /* Widen before adding: the 33-bit sum fits easily in 64 bits, and the
     * quotient is back in int32_t range by construction. */
    return (int32_t)(((int64_t)a + (int64_t)b) / 2);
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

static int32_t ref(int32_t a, int32_t b) { return (int32_t)(((int64_t)a + b) / 2); }

static void test_small_values(void) {
    check_eq((uintmax_t)avg_i32(10, 20), 15, __LINE__);
    check_eq((uintmax_t)avg_i32(-3, 0), (uintmax_t)(-1), __LINE__); /* truncates toward zero */
    check_eq((uintmax_t)avg_i32(3, 0), 1, __LINE__);
}

static void test_large_values_do_not_overflow(void) {
    check_eq((uintmax_t)avg_i32(INT32_MAX, INT32_MAX), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MIN, INT32_MIN), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MAX, INT32_MIN), (uintmax_t)ref(INT32_MAX, INT32_MIN),
             __LINE__);
    check_eq((uintmax_t)avg_i32(1100000000, 1200000000), 1150000000, __LINE__);
}

static void test_edge_sweep(void) {
    const int32_t edges[] = {INT32_MIN, INT32_MIN + 1, -3, -2, -1, 0, 1, 2, 3,
                             INT32_MAX - 1, INT32_MAX};
    for (size_t i = 0; i < 11; i++) {
        for (size_t j = 0; j < 11; j++) {
            check_eq((uintmax_t)avg_i32(edges[i], edges[j]), (uintmax_t)ref(edges[i], edges[j]),
                     __LINE__);
        }
    }
}

int main(void) {
    run("small values", test_small_values);
    run("large values do not overflow", test_large_values_do_not_overflow);
    run("edge sweep", test_edge_sweep);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
