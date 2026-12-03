/*
 * Exercise 03 - core (15 min) - Find the bug: averaging two readings
 *
 * A sensor-fusion routine averages two redundant int32_t position readings, in encoder counts.
 * It's been fine for months. Then a long move pushes both readings above 1,073,741,823, and the
 * averaged position jumps to a huge negative value. Built with -fsanitize=undefined, the program
 * stops with "signed integer overflow".
 *
 *     // Mathematical (a + b) / 2, truncated toward zero, for ALL int32_t inputs.
 *     int32_t avg_i32(int32_t a, int32_t b);
 *
 * Fix exercise.c. The result must equal ((int64_t)a + b) / 2 for every input.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

int32_t avg_i32(int32_t a, int32_t b) { return (a + b) / 2; }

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

/*
 * HINTS (read one at a time)
 *
 * 1. The sum of two int32_t values needs 33 bits.
 *
 * 2. The simplest fix widens: (int32_t)(((int64_t)a + b) / 2). On a Cortex-M that's a couple of
 *    extra instructions.
 *
 * 3. Without 64-bit math: a / 2 + b / 2 loses the remainders. Add back (a % 2 + b % 2) / 2. Check
 *    the signs carefully against the truncation-toward-zero requirement. The checks are exhaustive
 *    around the edges.
 *
 * FOLLOW-UP QUESTIONS
 *   - The same bug in a binary search, mid = (lo + hi) / 2, went unnoticed in widely used library
 *     code for years. What's the standard fix there, and why is it simpler? (Indices are
 *     non-negative: lo + (hi - lo) / 2.)
 *   - Why does -fwrapv "fix" the crash but not the answer?
 */
