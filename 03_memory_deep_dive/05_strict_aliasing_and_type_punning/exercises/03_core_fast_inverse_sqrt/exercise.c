/*
 * Exercise 03 - core (15-20 min) - The famous inverse square root, without UB
 *
 * Normalising vectors (IMU quaternions, surface normals, unit direction vectors in planners)
 * needs 1/sqrt(x). A well-known trick from 1990s game engines reinterprets the float's bits as
 * an integer, subtracts it from a magic constant to get a good first guess, and refines with
 * one Newton-Raphson step. The original code read the bits with a pointer cast: undefined
 * behaviour that modern compilers can break. Write it correctly.
 *
 *     // Approximate 1/sqrt(x) for x > 0: bit-level initial guess, then iterations
 *     // Newton steps y = y * (1.5f - 0.5f * x * y * y).
 *     float fast_rsqrt(float x, int iterations);
 *
 * Algorithm:
 *
 * 1. i = bits(x)
 * 2. i = 0x5F3759DF - (i >> 1)
 * 3. y = float_from_bits(i)
 * 4. repeat iterations times: y = y * (1.5f - 0.5f * x * y * y)
 *
 * RULES
 *   - Bit reinterpretation through memcpy only.
 *   - Relative error below 0.2% after one iteration and below 1e-5 after three (the checks test
 *     against 1.0f / sqrtf(x) over 1e-6 to 1e6).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* EMB-EXTRA-FLAGS: -lm */

/* ===================== YOUR CODE ===================== */

float fast_rsqrt(float x, int iterations) {
    (void)x;
    (void)iterations;
    return 0.0f; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Write two tiny helpers, bits_of(float) and float_of(uint32_t), using memcpy.
 *
 * 2. i >> 1 must be on an unsigned integer: the bits of a positive float are below 2^31, but keep
 *    the types honest.
 *
 * 3. Why does it work? A float's bit pattern is roughly a scaled, offset log2 of its value.
 *    Halving and negating the log gives log2 of 1/sqrt(x), and the constant restores the offset.
 *
 * FOLLOW-UP QUESTIONS
 *   - Is it still worth it? (Most FPUs, including the Cortex-M4F's, have fast VSQRT/VDIV, and SSE
 *     has rsqrtss. On an FPU-less M0 it can still win.)
 *   - Why can the pointer-cast version silently return a wrong value under -O2?
 */
