/*
 * Exercise 06 - core (20 min) - Reverse the bits of a word
 *
 * Bit reversal comes up when a peripheral shifts LSB-first but the protocol is MSB-first (or
 * the other way round), in reflected CRCs, and in FFT index permutation. Implement three
 * versions.
 *
 *     uint8_t  reverse8_table(uint8_t x);  // using a 16-entry nibble table
 *     uint32_t reverse32_loop(uint32_t x); // one bit per iteration
 *     uint32_t reverse32_swap(uint32_t x); // O(log n): swap halves, then quarters, ...
 *
 * RULES
 *   - No builtins. (__builtin_bitreverse32 exists in Clang only, and Cortex-M3+ has RBIT.)
 *   - reverse32_swap uses five mask-and-shift steps, with no loops.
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

uint8_t reverse8_table(uint8_t x) {
    return x; /* TODO */
}

uint32_t reverse32_loop(uint32_t x) {
    return x; /* TODO */
}

uint32_t reverse32_swap(uint32_t x) {
    return x; /* TODO */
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

static uint32_t ref32(uint32_t x) {
    uint32_t r = 0;
    for (unsigned i = 0; i < 32; i++) {
        if (x & (1u << i)) {
            r |= 1u << (31u - i);
        }
    }
    return r;
}

static void test_known_values(void) {
    check_eq((uintmax_t)reverse8_table(0x01), 0x80, __LINE__);
    check_eq((uintmax_t)reverse8_table(0xB4), 0x2D, __LINE__);
    check_eq((uintmax_t)reverse32_loop(1u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)reverse32_swap(0x00000001u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)reverse32_swap(0x12345678u), 0x1E6A2C48u, __LINE__);
    check_eq((uintmax_t)reverse32_loop(0xFFFF0000u), 0x0000FFFFu, __LINE__);
}

static void test_all_bytes(void) {
    for (unsigned b = 0; b < 256; b++) {
        check_eq((uintmax_t)reverse8_table((uint8_t)b), (uintmax_t)(ref32(b) >> 24), __LINE__);
    }
}

static void test_random_words(void) {
    uint32_t x = 0x9E3779B9u;
    for (int i = 0; i < 50000; i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        if (reverse32_loop(x) != ref32(x) || reverse32_swap(x) != ref32(x)) {
            check_eq((uintmax_t)reverse32_loop(x), (uintmax_t)ref32(x), __LINE__);
            check_eq((uintmax_t)reverse32_swap(x), (uintmax_t)ref32(x), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("known values", test_known_values);
    run("all bytes", test_all_bytes);
    run("random words", test_random_words);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Nibble table: rev4[16] = {0x0, 0x8, 0x4, 0xC, ...}. Reverse each nibble of the byte and swap
 *    the two nibbles.
 *
 * 2. Swap adjacent bits: ((x >> 1) & 0x55555555) | ((x & 0x55555555) << 1). Then pairs with
 *    0x33333333, nibbles with 0x0F0F0F0F, bytes with 0x00FF00FF, and finally the 16-bit halves.
 *
 * 3. reverse32_loop: shift the result left, OR in x & 1, shift x right, 32 times.
 */
