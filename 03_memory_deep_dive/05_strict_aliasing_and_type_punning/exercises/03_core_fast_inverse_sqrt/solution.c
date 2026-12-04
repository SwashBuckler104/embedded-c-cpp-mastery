/*
 * Solution 03 - The famous inverse square root, without UB
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution -lm && ./solution
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* EMB-EXTRA-FLAGS: -lm */

/* ===================== SOLUTION ===================== */

static uint32_t bits_of(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    return u;
}

static float float_of(uint32_t u) {
    float f;
    memcpy(&f, &u, sizeof f);
    return f;
}

float fast_rsqrt(float x, int iterations) {
    float y = float_of(0x5F3759DFu - (bits_of(x) >> 1));
    for (int k = 0; k < iterations; k++) {
        y = y * (1.5f - 0.5f * x * y * y);
    }
    return y;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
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

static double rel_err(float approx, float x) {
    const double exact = 1.0 / sqrt((double)x);
    return fabs((double)approx - exact) / exact;
}

static void test_accuracy_over_range(void) {
    double worst1 = 0.0;
    double worst3 = 0.0;
    for (double x = 1e-6; x < 1e6; x *= 1.37) {
        const double e1 = rel_err(fast_rsqrt((float)x, 1), (float)x);
        const double e3 = rel_err(fast_rsqrt((float)x, 3), (float)x);
        worst1 = e1 > worst1 ? e1 : worst1;
        worst3 = e3 > worst3 ? e3 : worst3;
    }
    check(worst1 < 2e-3, __LINE__);
    check(worst3 < 1e-5, __LINE__);
}

static void test_zero_iterations_is_the_raw_guess(void) {
    check(rel_err(fast_rsqrt(4.0f, 0), 4.0f) < 0.04, __LINE__); /* within ~3.5% before refinement */
    check_near(fast_rsqrt(4.0f, 3), 0.5f, 1e-5, __LINE__);
}

int main(void) {
    run("accuracy over range", test_accuracy_over_range);
    run("zero iterations is the raw guess", test_zero_iterations_is_the_raw_guess);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
