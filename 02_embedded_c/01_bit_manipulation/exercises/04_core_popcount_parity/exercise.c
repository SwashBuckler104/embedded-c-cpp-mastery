/*
 * Exercise 04 - core (15-20 min) - Count set bits and compute parity
 *
 * Population count shows up in error-flag summaries, Hamming distance between CRC words, and
 * counting active channels. Parity protects UART frames and register bus transfers. Implement
 * both without compiler builtins, then compare your versions against the builtins in the checks.
 *
 *     unsigned popcount_loop(uint32_t x);    // Kernighan: one iteration per set bit
 *     unsigned popcount_swar(uint32_t x);    // branch-free "SIMD within a register"
 *     unsigned parity32(uint32_t x);         // 1 if an odd number of bits are set
 *     unsigned hamming_distance(uint32_t a, uint32_t b);
 *
 * RULES
 *   - No __builtin_* and no lookup tables larger than 16 entries.
 *   - popcount_swar must contain no loops or branches.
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

unsigned popcount_loop(uint32_t x) {
    (void)x;
    return 0; /* TODO */
}

unsigned popcount_swar(uint32_t x) {
    (void)x;
    return 0; /* TODO */
}

unsigned parity32(uint32_t x) {
    (void)x;
    return 0; /* TODO */
}

unsigned hamming_distance(uint32_t a, uint32_t b) {
    (void)a;
    (void)b;
    return 0; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Kernighan's loop: while (x) { x &= x - 1; n++; }. Each step clears the lowest set bit.
 *
 * 2. SWAR: add adjacent 1-bit fields into 2-bit fields with x - ((x >> 1) & 0x55555555). Then go
 *    to 4-bit fields with the 0x33333333 mask, then bytes with 0x0F0F0F0F. A multiply by
 *    0x01010101 then sums the bytes into the top byte.
 *
 * 3. Parity: fold the word onto itself with XOR. x ^= x >> 16; x ^= x >> 8; ... until one bit
 *    remains. Hamming distance is popcount(a ^ b).
 *
 * FOLLOW-UP QUESTIONS
 *   - Which version is fastest on a Cortex-M0 (no CLZ, single-cycle multiply optional)? On a core
 *     with a POPCNT or VCNT instruction?
 *   - How would you popcount a 1 KB bitmap fast?
 */
