/*
 * Solution 04 - Count set bits and compute parity
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

unsigned popcount_loop(uint32_t x) {
    unsigned n = 0;
    while (x != 0u) {
        x &= x - 1u; /* clear the lowest set bit */
        n++;
    }
    return n;
}

unsigned popcount_swar(uint32_t x) {
    x = x - ((x >> 1) & 0x55555555u);                 /* 16 x 2-bit counts */
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u); /*  8 x 4-bit counts */
    x = (x + (x >> 4)) & 0x0F0F0F0Fu;                 /*  4 x 8-bit counts */
    return (unsigned)((x * 0x01010101u) >> 24);       /* sum of the bytes  */
}

unsigned parity32(uint32_t x) {
    x ^= x >> 16;
    x ^= x >> 8;
    x ^= x >> 4;
    x ^= x >> 2;
    x ^= x >> 1;
    return (unsigned)(x & 1u);
}

unsigned hamming_distance(uint32_t a, uint32_t b) { return popcount_swar(a ^ b); }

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

static uint32_t lcg(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

static void test_known_values(void) {
    check_eq((uintmax_t)popcount_loop(0), 0, __LINE__);
    check_eq((uintmax_t)popcount_swar(0), 0, __LINE__);
    check_eq((uintmax_t)popcount_loop(0xFFFFFFFFu), 32, __LINE__);
    check_eq((uintmax_t)popcount_swar(0xFFFFFFFFu), 32, __LINE__);
    check_eq((uintmax_t)popcount_swar(0x80000001u), 2, __LINE__);
    check_eq((uintmax_t)parity32(0), 0, __LINE__);
    check_eq((uintmax_t)parity32(0x80000000u), 1, __LINE__);
    check_eq((uintmax_t)parity32(0x3u), 0, __LINE__);
    check_eq((uintmax_t)hamming_distance(0xF0u, 0x0Fu), 8, __LINE__);
}

static void test_random_against_builtins(void) {
    uint32_t s = 12345u;
    for (int i = 0; i < 100000; i++) {
        const uint32_t x = lcg(&s);
        const unsigned want = (unsigned)__builtin_popcount(x);
        if (popcount_loop(x) != want || popcount_swar(x) != want ||
            parity32(x) != (unsigned)__builtin_parity(x)) {
            check_eq((uintmax_t)popcount_loop(x), (uintmax_t)want, __LINE__);
            check_eq((uintmax_t)popcount_swar(x), (uintmax_t)want, __LINE__);
            check_eq((uintmax_t)parity32(x), (uintmax_t)((unsigned)__builtin_parity(x)), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("known values", test_known_values);
    run("random against builtins", test_random_against_builtins);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
