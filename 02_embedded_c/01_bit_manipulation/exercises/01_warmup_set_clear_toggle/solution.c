/*
 * Solution 01 - Set, clear, toggle, test
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint32_t bit_set(uint32_t reg, unsigned n) { return reg | (1u << n); }

uint32_t bit_clear(uint32_t reg, unsigned n) { return reg & ~(1u << n); }

uint32_t bit_toggle(uint32_t reg, unsigned n) { return reg ^ (1u << n); }

bool bit_test(uint32_t reg, unsigned n) { return (reg & (1u << n)) != 0u; }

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
