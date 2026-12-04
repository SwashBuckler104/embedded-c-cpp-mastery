/*
 * Solution 01 - Float bits without UB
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

_Static_assert(sizeof(float) == sizeof(uint32_t), "binary32 float expected");
_Static_assert(sizeof(double) == sizeof(uint64_t), "binary64 double expected");

uint32_t f32_to_bits(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    return u;
}

float bits_to_f32(uint32_t u) {
    float f;
    memcpy(&f, &u, sizeof f);
    return f;
}

uint64_t f64_to_bits(double d) {
    uint64_t u;
    memcpy(&u, &d, sizeof u);
    return u;
}

float f32_negate_bits(float f) { return bits_to_f32(f32_to_bits(f) ^ 0x80000000u); }

/* ============ CHECKS (same as exercise.c) ============ */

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
