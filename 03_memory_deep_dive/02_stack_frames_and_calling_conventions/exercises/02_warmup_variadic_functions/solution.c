/*
 * Solution 02 - Variadic functions: `va_list`, promotions and `va_copy`
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

int max_of(int count, ...) {
    va_list ap;
    va_start(ap, count);
    int best = va_arg(ap, int);
    for (int i = 1; i < count; i++) {
        const int v = va_arg(ap, int);
        if (v > best) {
            best = v;
        }
    }
    va_end(ap);
    return best;
}

long sum_until_zero(int first, ...) {
    long sum = 0;
    if (first == 0) {
        return 0;
    }
    sum += first;
    va_list ap;
    va_start(ap, first);
    for (int v = va_arg(ap, int); v != 0; v = va_arg(ap, int)) {
        sum += v;
    }
    va_end(ap);
    return sum;
}

double mean_of(int count, ...) {
    if (count <= 0) {
        return 0.0;
    }
    va_list ap;
    va_start(ap, count);
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        sum += va_arg(ap, double); /* a float argument was promoted to double by the caller */
    }
    va_end(ap);
    return sum / count;
}

void min_max(int *min, int *max, int count, ...) {
    va_list ap, ap2;
    va_start(ap, count);
    va_copy(ap2, ap);
    int lo = va_arg(ap, int);
    for (int i = 1; i < count; i++) {
        const int v = va_arg(ap, int);
        lo = v < lo ? v : lo;
    }
    va_end(ap);
    int hi = va_arg(ap2, int);
    for (int i = 1; i < count; i++) {
        const int v = va_arg(ap2, int);
        hi = v > hi ? v : hi;
    }
    va_end(ap2);
    *min = lo;
    *max = hi;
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
