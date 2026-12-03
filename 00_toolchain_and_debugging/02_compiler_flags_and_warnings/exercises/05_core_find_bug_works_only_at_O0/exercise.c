/*
 * Exercise 05 - core (15-20 min) - Find the bug: the overflow checks that vanish in release builds
 *
 * A motor-controller library guards its arithmetic with three helper predicates. The developer
 * tested them in a Clang -O0 build, where they "worked". In the release build (-O2), every one
 * of them always returns false, and the controller happily overflows. This exercise is compiled
 * with -O2 (see the EMB-EXTRA-FLAGS line in the source) so you see what release firmware
 * sees.
 *
 *     bool add_overflows(int32_t a, int32_t b);   // would a + b overflow int32_t?
 *     bool negate_overflows(int32_t x);           // would -x overflow?
 *     bool doubling_overflows(int32_t x);         // would 2 * x overflow?
 *
 * Find out why the checks disappear, and rewrite them so they're correct at every optimisation
 * level, with no undefined behaviour at all.
 *
 * Things to try: gcc -O2 -S exercise.c -o - (look for the function bodies), and run the checks
 * with -fsanitize=address,undefined.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O2 -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* ===================== YOUR CODE ===================== */

/* EMB-EXTRA-FLAGS: -O2 */

bool add_overflows(int32_t a, int32_t b) {
    return (b > 0 && a + b < a) || (b < 0 && a + b > a); /* "did it wrap?" */
}

bool negate_overflows(int32_t x) {
    return abs(x) < 0; /* "abs(INT32_MIN) is negative" */
}

bool doubling_overflows(int32_t x) {
    return (x * 2) / 2 != x; /* "the round trip changed it" */
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Each check first performs the overflowing operation and then inspects the result. What does
 *    the C standard say about signed overflow?
 *
 * 2. Signed overflow is undefined behaviour, so the compiler may assume it never happens. Then a +
 *    b < a with b > 0 "can't" be true, and the whole function folds to return false. GCC does this
 *    even at -O0 for some patterns. UBSan reports the overflow at run time.
 *
 * 3. Compare against the limits before operating: b > 0 ? a > INT32_MAX - b : a < INT32_MIN - b, x
 *    == INT32_MIN, and x > INT32_MAX / 2 || x < INT32_MIN / 2. Or use __builtin_add_overflow (GCC,
 *    Clang) or C23 ckd_add.
 */
