/*
 * Exercise 01 - warm-up (5-10 min) - Float bits without UB
 *
 *     uint32_t f32_to_bits(float f);
 *     float    bits_to_f32(uint32_t u);
 *     uint64_t f64_to_bits(double d);
 *     // Flip the sign by toggling bit 31 (works for NaN and +-0, unlike -f in some modes).
 *     float    f32_negate_bits(float f);
 *
 * RULES
 *   - No pointer casts between float * and uint32_t * (aliasing violation).
 *   - No unions (valid in C, but use the approach that also works in C++): memcpy.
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

uint32_t f32_to_bits(float f) {
    (void)f;
    return 0; /* TODO */
}

float bits_to_f32(uint32_t u) {
    (void)u;
    return 0.0f; /* TODO */
}

uint64_t f64_to_bits(double d) {
    (void)d;
    return 0; /* TODO */
}

float f32_negate_bits(float f) {
    return f; /* TODO */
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

static void test_known_patterns(void) {
    check_eq((uintmax_t)f32_to_bits(1.0f), 0x3F800000u, __LINE__);
    check_eq((uintmax_t)f32_to_bits(-2.0f), 0xC0000000u, __LINE__);
    check_eq((uintmax_t)f32_to_bits(0.0f), 0u, __LINE__);
    check_eq((uintmax_t)f64_to_bits(1.0), 0x3FF0000000000000ull, __LINE__);
    check(bits_to_f32(0x40490FDBu) == 3.14159274f, __LINE__);
}

static void test_round_trip_and_special_values(void) {
    const float vals[] = {0.1f, -123.456f, 1e-40f /* subnormal */, INFINITY};
    for (int i = 0; i < 4; i++) {
        check(bits_to_f32(f32_to_bits(vals[i])) == vals[i], __LINE__);
    }
    check(isnan(bits_to_f32(0x7FC00000u)), __LINE__);
}

static void test_negate_by_bits(void) {
    check(f32_negate_bits(1.5f) == -1.5f, __LINE__);
    check_eq((uintmax_t)f32_to_bits(f32_negate_bits(0.0f)), 0x80000000u, __LINE__); /* -0.0 */
    check(signbit(f32_negate_bits(NAN)), __LINE__);
}

int main(void) {
    run("known patterns", test_known_patterns);
    run("round trip and special values", test_round_trip_and_special_values);
    run("negate by bits", test_negate_by_bits);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. uint32_t u; memcpy(&u, &f, sizeof u); return u;
 *
 * 2. Add _Static_assert(sizeof(float) == sizeof(uint32_t), "...") so the code fails to compile on
 *    an exotic platform instead of misbehaving.
 *
 * 3. Look at the -O2 assembly: the memcpy disappears into a register move.
 */
