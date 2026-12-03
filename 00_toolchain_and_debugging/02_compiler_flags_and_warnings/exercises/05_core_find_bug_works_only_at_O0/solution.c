/*
 * Solution 05 - Find the bug: the overflow checks that vanish in release builds
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O2 -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* ===================== SOLUTION ===================== */

/* EMB-EXTRA-FLAGS: -O2 */

/* Bug was: each check performed the signed overflow first and inspected the
 * result afterwards. Signed overflow is UB, so the compiler assumes it can't
 * happen and folds every check to false. Compare with the limits first. */

bool add_overflows(int32_t a, int32_t b) {
    return b > 0 ? a > INT32_MAX - b : a < INT32_MIN - b;
}

bool negate_overflows(int32_t x) { return x == INT32_MIN; }

bool doubling_overflows(int32_t x) { return x > INT32_MAX / 2 || x < INT32_MIN / 2; }

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_add(void) {
    check(!add_overflows(1, 2), __LINE__);
    check(!add_overflows(INT32_MAX, 0), __LINE__);
    check(!add_overflows(INT32_MAX - 1, 1), __LINE__);
    check(add_overflows(INT32_MAX, 1), __LINE__);
    check(add_overflows(INT32_MIN, -1), __LINE__);
    check(!add_overflows(INT32_MIN, 0), __LINE__);
    check(add_overflows(2000000000, 2000000000), __LINE__);
    check(!add_overflows(INT32_MIN, INT32_MAX), __LINE__);
}

static void test_negate(void) {
    check(negate_overflows(INT32_MIN), __LINE__);
    check(!negate_overflows(INT32_MIN + 1), __LINE__);
    check(!negate_overflows(0), __LINE__);
    check(!negate_overflows(INT32_MAX), __LINE__);
}

static void test_doubling(void) {
    check(!doubling_overflows(1073741823), __LINE__);  /* 2^30 - 1 */
    check(doubling_overflows(1073741824), __LINE__);   /* 2^30 */
    check(!doubling_overflows(-1073741824), __LINE__); /* -2^30: 2x is INT32_MIN, fits */
    check(doubling_overflows(-1073741825), __LINE__);
    check(!doubling_overflows(0), __LINE__);
}

int main(void) {
    run("add", test_add);
    run("negate", test_negate);
    run("doubling", test_doubling);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
