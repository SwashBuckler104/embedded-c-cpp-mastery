/*
 * Solution 01 - Overflow-checked addition and subtraction
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool add_i32_checked(int32_t a, int32_t b, int32_t *out) {
    if ((b > 0 && a > INT32_MAX - b) || (b < 0 && a < INT32_MIN - b)) {
        return false;
    }
    *out = a + b;
    return true;
}

bool sub_i32_checked(int32_t a, int32_t b, int32_t *out) {
    if ((b < 0 && a > INT32_MAX + b) || (b > 0 && a < INT32_MIN + b)) {
        return false;
    }
    *out = a - b;
    return true;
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
