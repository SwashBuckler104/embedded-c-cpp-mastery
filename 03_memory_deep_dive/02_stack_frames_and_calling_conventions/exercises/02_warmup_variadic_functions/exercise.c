/*
 * Exercise 02 - warm-up (15-20 min) - Variadic functions: `va_list`, promotions and `va_copy`
 *
 * A variadic function receives no type information: the caller pushes or passes arguments
 * according to the calling convention after the default argument promotions (char, short and
 * bool become int; float becomes double), and the callee must ask va_arg for exactly the
 * promoted type. Asking for float or char is undefined behaviour.
 *
 *     // The largest of count ints (count >= 1).
 *     int max_of(int count, ...);
 *
 *     // Sum of int arguments up to (not including) a terminating 0 sentinel.
 *     long sum_until_zero(int first, ...);
 *
 *     // Mean of count values that callers pass as float or double.
 *     double mean_of(int count, ...);
 *
 *     // Write both the minimum and maximum of count ints, walking the list twice with va_copy
 *     // (once per result) to practise it. count >= 1.
 *     void min_max(int *min, int *max, int count, ...);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

int max_of(int count, ...) {
    /* TODO */
    return count;
}

long sum_until_zero(int first, ...) {
    /* TODO */
    return first;
}

double mean_of(int count, ...) {
    /* TODO */
    (void)count;
    return 0.0;
}

void min_max(int *min, int *max, int count, ...) {
    /* TODO */
    (void)count;
    *min = 0;
    *max = 0;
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

static int check_near(double got, double want, double tol, int line) {
    const double diff = got > want ? got - want : want - got;
    if (!(diff <= tol)) {
        printf("      line %d: got %g, expected %g (+/- %g)\n", line, got, want, tol);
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

static void test_max_of_ints_and_promoted_types(void) {
    check_eq((uintmax_t)max_of(1, -5), (uintmax_t)(-5), __LINE__);
    check_eq((uintmax_t)max_of(4, 3, 9, -2, 7), 9, __LINE__);
    const char c = 100;
    const short s = -300;
    const int8_t i8 = 127;
    check_eq((uintmax_t)max_of(3, c, s, i8), 127, __LINE__); /* all arrive as int */
}

static void test_sentinel_terminated(void) {
    check_eq((uintmax_t)sum_until_zero(0), 0, __LINE__);
    check_eq((uintmax_t)sum_until_zero(5, 0), 5, __LINE__);
    /* stops at the sentinel */
    check_eq((uintmax_t)sum_until_zero(1, 2, 3, 4, 0, 99), 10, __LINE__);
}

static void test_floats_arrive_as_doubles(void) {
    const float a = 1.25f, b = 2.75f;
    check_near(mean_of(2, a, b), 2.0, 1e-12, __LINE__);
    check_near(mean_of(3, 1.0, 2.0, 6.0), 3.0, 1e-12, __LINE__);
    check_near(mean_of(0), 0.0, 0.0, __LINE__);
}

static void test_two_walks_with_va_copy(void) {
    int lo = 0, hi = 0;
    min_max(&lo, &hi, 5, 4, -8, 15, 0, 3);
    check_eq((uintmax_t)lo, (uintmax_t)(-8), __LINE__);
    check_eq((uintmax_t)hi, 15, __LINE__);
    min_max(&lo, &hi, 1, 42);
    check_eq((uintmax_t)lo, 42, __LINE__);
    check_eq((uintmax_t)hi, 42, __LINE__);
}

int main(void) {
    run("max of ints and promoted types", test_max_of_ints_and_promoted_types);
    run("sentinel terminated", test_sentinel_terminated);
    run("floats arrive as doubles", test_floats_arrive_as_doubles);
    run("two walks with va copy", test_two_walks_with_va_copy);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. va_start(ap, last_named), then va_arg(ap, int) or va_arg(ap, double), then va_end(ap).
 *
 * 2. va_copy(ap2, ap) before the first walk gives a second, independent cursor; each copy needs
 *    its own va_end.
 *
 * 3. In sum_until_zero, first is a named parameter, so it isn't in the va_list: handle it before
 *    the loop (and stop at once if it's already 0).
 */
