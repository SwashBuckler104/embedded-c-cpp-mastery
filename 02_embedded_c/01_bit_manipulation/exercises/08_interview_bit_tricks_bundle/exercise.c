/*
 * Exercise 08 - interview (25-30 min) - The bit-trick round
 *
 * Four rapid-fire questions from a typical embedded interview. Each is short. The follow-ups
 * are where interviewers dig.
 *
 *     bool     is_pow2(uint32_t x);                       // exactly one bit set
 *     // Swap two values with XOR, no temporary. Must also work when a == b (same object).
 *     void     swap_xor(uint32_t *a, uint32_t *b);
 *     // Sign-extend the low bits bits of v (1 <= bits <= 32) to int32_t.
 *     // Example: a 12-bit ADC two's-complement reading 0xFFE -> -2.
 *     int32_t  sign_extend(uint32_t v, unsigned bits);
 *     // Round x up to a multiple of 8 without +, -, *, / or %.
 *     uint32_t round_up8(uint32_t x);  // x <= 0xFFFFFFF8
 *
 * RULES
 *   - No builtins, no branches in is_pow2, and no implementation-defined behaviour in
 *     sign_extend. (Right-shifting a negative value and converting an out-of-range unsigned value
 *     to signed are both implementation-defined.)
 *   - round_up8 may only use bitwise operators and comparisons. That rules out the usual (x + 7)
 *     & ~7.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

bool is_pow2(uint32_t x) {
    (void)x;
    return false; /* TODO */
}

void swap_xor(uint32_t *a, uint32_t *b) {
    *a ^= *b; /* TODO: breaks when a == b */
    *b ^= *a;
    *a ^= *b;
}

int32_t sign_extend(uint32_t v, unsigned bits) {
    (void)v;
    (void)bits;
    return 0; /* TODO */
}

uint32_t round_up8(uint32_t x) {
    return x; /* TODO */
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

static void test_pow2(void) {
    check(!is_pow2(0), __LINE__);
    check(is_pow2(1), __LINE__);
    check(is_pow2(0x80000000u), __LINE__);
    check(!is_pow2(0xFFFFFFFFu), __LINE__);
    check(!is_pow2(6), __LINE__);
    for (unsigned i = 0; i < 32; i++) {
        check(is_pow2(1u << i), __LINE__);
    }
}

static void test_xor_swap_distinct_and_same(void) {
    uint32_t a = 0x1234u;
    uint32_t b = 0xABCDu;
    swap_xor(&a, &b);
    check_eq((uintmax_t)a, 0xABCDu, __LINE__);
    check_eq((uintmax_t)b, 0x1234u, __LINE__);
    uint32_t c = 42u;
    swap_xor(&c, &c);
    check_eq((uintmax_t)c, 42u, __LINE__);
}

static void test_sign_extension(void) {
    check_eq((uintmax_t)sign_extend(0xFFEu, 12), (uintmax_t)(-2), __LINE__);
    check_eq((uintmax_t)sign_extend(0x7FFu, 12), 2047, __LINE__);
    check_eq((uintmax_t)sign_extend(0x800u, 12), (uintmax_t)(-2048), __LINE__);
    /* bits above the field ignored */
    check_eq((uintmax_t)sign_extend(0xABCDEFFEu, 12), (uintmax_t)(-2), __LINE__);
    check_eq((uintmax_t)sign_extend(1u, 1), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)sign_extend(0u, 1), 0, __LINE__);
    check_eq((uintmax_t)sign_extend(0xFFFFFFFFu, 32), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)sign_extend(0x80000000u, 32), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)sign_extend(0x40000000u, 31), (uintmax_t)(-1073741824), __LINE__);
}

static void test_round_up_to_8(void) {
    check_eq((uintmax_t)round_up8(0), 0, __LINE__);
    check_eq((uintmax_t)round_up8(1), 8, __LINE__);
    check_eq((uintmax_t)round_up8(8), 8, __LINE__);
    check_eq((uintmax_t)round_up8(9), 16, __LINE__);
    check_eq((uintmax_t)round_up8(0xFFFFFFF1u), 0xFFFFFFF8u, __LINE__);
    for (uint32_t x = 0; x < 5000; x++) {
        if (round_up8(x) != ((x + 7u) & ~7u)) {
            check_eq((uintmax_t)round_up8(x), (uintmax_t)((x + 7u) & ~7u), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("pow2", test_pow2);
    run("xor swap distinct and same", test_xor_swap_distinct_and_same);
    run("sign extension", test_sign_extension);
    run("round up to 8", test_round_up_to_8);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. is_pow2: x && !(x & (x - 1)). Is that branch-free? (&& short-circuits; (x != 0) & ...
 *    doesn't.)
 *
 * 2. swap_xor with a == b: the first XOR zeroes the shared value. Check a != b first.
 *
 * 3. sign_extend: mask to bits, flip the sign bit m = 1u << (bits - 1), and compute (int32_t)(v ^
 *    m) - (int32_t)m when bits < 32. Think about why that's in range. Handle bits == 32
 *    separately: a plain memcpy into an int32_t is defined. For round_up8, if any of the low 3
 *    bits is set, clear them and add 8, where "add 8" is done with XOR and carry propagation, or
 *    by noticing it's an increment of x >> 3.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is XOR swap slower than a temporary on modern CPUs? (It creates a serial dependency
 *     chain, and register renaming makes a temporary free.)
 *   - When can the compiler prove a != b? (restrict.)
 *   - What does (int32_t)0xFFFFFFFFu give on GCC, and is that portable C?
 */
