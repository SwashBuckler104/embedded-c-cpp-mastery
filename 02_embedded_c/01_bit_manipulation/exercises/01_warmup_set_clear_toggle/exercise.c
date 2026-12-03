/*
 * Exercise 01 - warm-up (5 min) - Set, clear, toggle, test
 *
 * Write the four single-bit operations on a 32-bit register value. n is in 0..31.
 *
 * RULES
 *   - No UB for n == 31: use an unsigned 1u.
 *   - Each function is a single expression.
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

/* ===================== YOUR CODE ===================== */

uint32_t bit_set(uint32_t reg, unsigned n) {
    (void)n;
    return reg; /* TODO */
}

uint32_t bit_clear(uint32_t reg, unsigned n) {
    (void)n;
    return reg; /* TODO */
}

uint32_t bit_toggle(uint32_t reg, unsigned n) {
    (void)n;
    return reg; /* TODO */
}

bool bit_test(uint32_t reg, unsigned n) {
    (void)reg;
    (void)n;
    return false; /* TODO */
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

static void test_set_each_bit(void) {
    for (unsigned n = 0; n < 32; n++) {
        check_eq((uintmax_t)bit_set(0u, n), (uintmax_t)((uint32_t)1u << n), __LINE__);
        check_eq((uintmax_t)bit_set(0xFFFFFFFFu, n), 0xFFFFFFFFu, __LINE__);
    }
}

static void test_clear_each_bit(void) {
    for (unsigned n = 0; n < 32; n++) {
        check_eq((uintmax_t)bit_clear(0xFFFFFFFFu, n), (uintmax_t)(~((uint32_t)1u << n)), __LINE__);
        check_eq((uintmax_t)bit_clear(0u, n), 0u, __LINE__);
    }
}

static void test_toggle_twice_is_identity(void) {
    const uint32_t v = 0xA5A5F00Fu;
    for (unsigned n = 0; n < 32; n++) {
        check(bit_toggle(v, n) != v, __LINE__);
        check_eq((uintmax_t)bit_toggle(bit_toggle(v, n), n), (uintmax_t)v, __LINE__);
    }
}

static void test_test_returns_bool(void) {
    check(bit_test(0x80000000u, 31) == true, __LINE__);
    check(bit_test(0x80000000u, 30) == false, __LINE__);
    check(bit_test(0x00000100u, 8) == true, __LINE__);
}

int main(void) {
    run("set each bit", test_set_each_bit);
    run("clear each bit", test_clear_each_bit);
    run("toggle twice is identity", test_toggle_twice_is_identity);
    run("test returns bool", test_test_returns_bool);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The mask is 1u << n. OR sets, AND-NOT clears, XOR toggles.
 *
 * 2. bit_test must return exactly true/false, not the masked value. Compare with != 0u.
 *
 * 3. With a plain 1, 1 << 31 shifts into the sign bit of an int, which is UB in C.
 */
