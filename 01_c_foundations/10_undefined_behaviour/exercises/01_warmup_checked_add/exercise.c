/*
 * Exercise 01 - warm-up (10 min) - Overflow-checked addition and subtraction
 *
 * Implement addition and subtraction of int32_t that report overflow instead of performing it.
 * On overflow, return false and leave *out unchanged.
 *
 * RULES
 *   - Never evaluate an overflowing signed expression. The checks run under UBSan, which aborts on
 *     the first one.
 *   - No compiler builtins and no 64-bit types. Use pre-condition tests against INT32_MAX and
 *     INT32_MIN.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

bool add_i32_checked(int32_t a, int32_t b, int32_t *out) {
    (void)a;
    (void)b;
    (void)out;
    return false; /* TODO */
}

bool sub_i32_checked(int32_t a, int32_t b, int32_t *out) {
    (void)a;
    (void)b;
    (void)out;
    return false; /* TODO */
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

static const int32_t kValues[] = {INT32_MIN, INT32_MIN + 1, -1000000, -2, -1, 0, 1, 2,
                                  1000000, INT32_MAX - 1, INT32_MAX};

static void test_add_matches_64bit_reference(void) {
    for (size_t i = 0; i < sizeof kValues / sizeof kValues[0]; i++) {
        for (size_t j = 0; j < sizeof kValues / sizeof kValues[0]; j++) {
            const int64_t exact = (int64_t)kValues[i] + kValues[j];
            const int fits = exact >= INT32_MIN && exact <= INT32_MAX;
            int32_t r = 12345;
            const bool ok = add_i32_checked(kValues[i], kValues[j], &r);
            check_eq((uintmax_t)ok, (uintmax_t)fits, __LINE__);
            check_eq((uintmax_t)r, (uintmax_t)(fits ? (int32_t)exact : 12345), __LINE__);
        }
    }
}

static void test_sub_matches_64bit_reference(void) {
    for (size_t i = 0; i < sizeof kValues / sizeof kValues[0]; i++) {
        for (size_t j = 0; j < sizeof kValues / sizeof kValues[0]; j++) {
            const int64_t exact = (int64_t)kValues[i] - kValues[j];
            const int fits = exact >= INT32_MIN && exact <= INT32_MAX;
            int32_t r = 12345;
            const bool ok = sub_i32_checked(kValues[i], kValues[j], &r);
            check_eq((uintmax_t)ok, (uintmax_t)fits, __LINE__);
            check_eq((uintmax_t)r, (uintmax_t)(fits ? (int32_t)exact : 12345), __LINE__);
        }
    }
}

int main(void) {
    run("add matches 64bit reference", test_add_matches_64bit_reference);
    run("sub matches 64bit reference", test_sub_matches_64bit_reference);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. a + b overflows upwards only if b > 0 and a > INT32_MAX - b. Does INT32_MAX - b itself
 *    overflow when b > 0?
 *
 * 2. Downwards: b < 0 and a < INT32_MIN - b.
 *
 * 3. For subtraction, don't compute -b, because -INT32_MIN overflows. Derive the conditions
 *    directly: a - b overflows upwards if b < 0 && a > INT32_MAX + b.
 */
