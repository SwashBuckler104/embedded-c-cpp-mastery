/*
 * Exercise 07 - interview (20-30 min) - Integer square root, and a Q16.16 square root
 *
 * "Compute the square root of a 32-bit integer without floating point." Vector magnitudes (a
 * 2-D velocity, an IMU's acceleration norm), RMS current, and distance checks all need it on
 * FPU-less MCUs.
 *
 *     uint16_t isqrt32(uint32_t x);        // floor(sqrt(x))
 *     uint32_t isqrt64(uint64_t x);        // floor(sqrt(x))
 *     // sqrt of an unsigned Q16.16 value, as Q16.16, rounded down
 *     uint32_t sqrt_q16(uint32_t x_q16);
 *
 * RULES
 *   - No floating point, no division in the loop. The digit-by-digit (bitwise) method is ideal:
 *     it determines one result bit per iteration with only shifts, adds and compares.
 *   - Exact for every input: r * r <= x < (r + 1) * (r + 1).
 *
 *   Expected complexity: O(number of bits).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

uint16_t isqrt32(uint32_t x) {
    /* TODO: way too slow and wrong for large x */
    uint32_t r = 0;
    while (r * r < x && r < 65535u) {
        r++;
    }
    return (uint16_t)r;
}

uint32_t isqrt64(uint64_t x) {
    /* TODO */
    (void)x;
    return 0;
}

uint32_t sqrt_q16(uint32_t x_q16) {
    /* TODO */
    (void)x_q16;
    return 0;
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

static int exact32(uint32_t x, uint32_t r) {
    return (uint64_t)r * r <= x && ((uint64_t)r + 1) * (r + 1) > x;
}

static void test_isqrt32_small_and_special(void) {
    check_eq((uintmax_t)isqrt32(0), 0, __LINE__);
    check_eq((uintmax_t)isqrt32(1), 1, __LINE__);
    check_eq((uintmax_t)isqrt32(3), 1, __LINE__);
    check_eq((uintmax_t)isqrt32(4), 2, __LINE__);
    check_eq((uintmax_t)isqrt32(99), 9, __LINE__);
    check_eq((uintmax_t)isqrt32(100), 10, __LINE__);
    check_eq((uintmax_t)isqrt32(0xFFFFFFFFu), 65535, __LINE__);
    check_eq((uintmax_t)isqrt32(65535u * 65535u), 65535, __LINE__);
    check_eq((uintmax_t)isqrt32(65535u * 65535u - 1u), 65534, __LINE__);
}

static void test_isqrt32_exact_everywhere_sampled(void) {
    unsigned bad = 0;
    for (uint64_t x = 0; x <= 0xFFFFFFFFull; x += 65521u) {
        bad += !exact32((uint32_t)x, isqrt32((uint32_t)x));
    }
    for (uint32_t r = 0; r < 65536u; r += 7u) { /* around perfect squares */
        uint32_t sq = r * r;
        bad += !exact32(sq, isqrt32(sq));
        if (sq > 0) {
            bad += !exact32(sq - 1u, isqrt32(sq - 1u));
        }
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
}

static void test_isqrt64(void) {
    check_eq((uintmax_t)isqrt64(0), 0, __LINE__);
    check_eq((uintmax_t)isqrt64(1ull << 62), (uintmax_t)(1u << 31), __LINE__);
    check_eq((uintmax_t)isqrt64(0xFFFFFFFFFFFFFFFFull), 0xFFFFFFFFu, __LINE__);
    check_eq((uintmax_t)isqrt64(1000000000000ull), 1000000u, __LINE__);
    check_eq((uintmax_t)isqrt64(999999999999ull), 999999u, __LINE__);
}

static void test_sqrt_q16(void) {
    check_eq((uintmax_t)sqrt_q16(4u << 16), (uintmax_t)(2u << 16), __LINE__);   /* sqrt(4) = 2 */
    check_eq((uintmax_t)sqrt_q16(1u << 16), (uintmax_t)(1u << 16), __LINE__);
    /* sqrt(0.25) = 0.5 */
    check_eq((uintmax_t)sqrt_q16(1u << 14), (uintmax_t)(1u << 15), __LINE__);
    check_eq((uintmax_t)sqrt_q16(2u << 16), 92681u, __LINE__);     /* 1.41421 * 65536 = 92681.9 */
    /* sqrt(65536 - 2^-16) * 65536, floored */
    check_eq((uintmax_t)sqrt_q16(0xFFFFFFFFu), 16777215u, __LINE__);
}

int main(void) {
    run("isqrt32 small and special", test_isqrt32_small_and_special);
    run("isqrt32 exact everywhere sampled", test_isqrt32_exact_everywhere_sampled);
    run("isqrt64", test_isqrt64);
    run("sqrt q16", test_sqrt_q16);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Bitwise method: start bit at the highest power of four <= x (1u << 30 for 32-bit). For each
 *    step: if x >= res + bit, then x -= res + bit; res = (res >> 1) + bit; else res >>= 1;. Then
 *    bit >>= 2.
 *
 * 2. isqrt64 is the same with 1ull << 62 as the starting bit.
 *
 * 3. sqrt_q16(x) = isqrt64((uint64_t)x << 16): the result has 16 fraction bits, and it fits in 32
 *    bits because sqrt(2^48) = 2^24.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does sqrt_q16 need a 64-bit intermediate? (sqrt(x / 2^16) * 2^16 = sqrt(x * 2^16).)
 *   - How does Newton's method compare? What's its starting guess problem?
 */
