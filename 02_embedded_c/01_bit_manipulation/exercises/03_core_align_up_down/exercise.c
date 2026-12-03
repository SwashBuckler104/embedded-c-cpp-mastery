/*
 * Exercise 03 - core (15 min) - Align up, align down
 *
 * Allocators, DMA descriptors, flash page writes and MPU regions all need addresses and sizes
 * rounded to a power-of-two boundary.
 *
 *     // align is a power of two (1, 2, 4, ... 2^31).
 *     uintptr_t align_down(uintptr_t x, uintptr_t align);
 *     uintptr_t align_up(uintptr_t x, uintptr_t align);   // returns 0 if the result would overflow
 *     bool      is_aligned(uintptr_t x, uintptr_t align);
 *     // Bytes to add to x to reach the next boundary (0 if already aligned).
 *     uintptr_t align_padding(uintptr_t x, uintptr_t align);
 *
 * RULES
 *   - No division or modulo: use masks.
 *   - Detect overflow in align_up: align_up(UINTPTR_MAX - 2, 16) can't be represented.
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

uintptr_t align_down(uintptr_t x, uintptr_t align) {
    (void)align;
    return x; /* TODO */
}

uintptr_t align_up(uintptr_t x, uintptr_t align) {
    (void)align;
    return x; /* TODO */
}

bool is_aligned(uintptr_t x, uintptr_t align) {
    (void)x;
    (void)align;
    return false; /* TODO */
}

uintptr_t align_padding(uintptr_t x, uintptr_t align) {
    (void)x;
    (void)align;
    return 1; /* TODO */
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

static void test_down_and_up(void) {
    check_eq((uintmax_t)align_down(100, 32), 96, __LINE__);
    check_eq((uintmax_t)align_up(100, 32), 128, __LINE__);
    check_eq((uintmax_t)align_up(128, 32), 128, __LINE__);
    check_eq((uintmax_t)align_down(128, 32), 128, __LINE__);
    check_eq((uintmax_t)align_up(0, 4096), 0, __LINE__);
    check_eq((uintmax_t)align_up(1, 4096), 4096, __LINE__);
    check_eq((uintmax_t)align_up(13, 1), 13, __LINE__);
}

static void test_is_aligned_and_padding(void) {
    check(is_aligned(0x20000000u, 8), __LINE__);
    check(!is_aligned(0x20000004u, 8), __LINE__);
    check(is_aligned(7, 1), __LINE__);
    check_eq((uintmax_t)align_padding(100, 32), 28, __LINE__);
    check_eq((uintmax_t)align_padding(96, 32), 0, __LINE__);
    check_eq((uintmax_t)align_padding(1, 2), 1, __LINE__);
}

static void test_overflow_detected(void) {
    check_eq((uintmax_t)align_up(UINTPTR_MAX - 2u, 16), 0, __LINE__);
    /* already aligned */
    check_eq((uintmax_t)align_up(UINTPTR_MAX - 15u, 16), (uintmax_t)(UINTPTR_MAX - 15u), __LINE__);
    check_eq((uintmax_t)align_down(UINTPTR_MAX, 16), (uintmax_t)(UINTPTR_MAX - 15u), __LINE__);
}

static void test_sweep_against_division(void) {
    for (uintptr_t a = 1; a <= 256; a <<= 1) {
        for (uintptr_t x = 0; x < 1000; x++) {
            const uintptr_t down = (x / a) * a;
            const uintptr_t up = ((x + a - 1) / a) * a;
            if (align_down(x, a) != down || align_up(x, a) != up ||
                align_padding(x, a) != up - x || is_aligned(x, a) != (x % a == 0)) {
                check_eq((uintmax_t)align_down(x, a), (uintmax_t)down, __LINE__);
                check_eq((uintmax_t)align_up(x, a), (uintmax_t)up, __LINE__);
                return;
            }
        }
    }
}

int main(void) {
    run("down and up", test_down_and_up);
    run("is aligned and padding", test_is_aligned_and_padding);
    run("overflow detected", test_overflow_detected);
    run("sweep against division", test_sweep_against_division);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. For a power-of-two a, a - 1 is a mask of the low bits. x & ~(a - 1) drops them.
 *
 * 2. align_up(x) = align_down(x + a - 1). That addition is where the overflow can happen.
 *
 * 3. Padding is (a - (x & (a - 1))) & (a - 1), or (0 - x) & (a - 1) with unsigned wrap-around.
 */
