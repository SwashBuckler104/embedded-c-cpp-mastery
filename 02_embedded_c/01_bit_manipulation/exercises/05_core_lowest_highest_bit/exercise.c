/*
 * Exercise 05 - core (20 min) - Lowest bit, highest bit, next power of two
 *
 * An RTOS scheduler finds the highest-priority ready task by locating the highest set bit in a
 * ready bitmap. A buddy allocator rounds sizes up to the next power of two. Implement these
 * without builtins.
 *
 *     uint32_t lowest_set_bit(uint32_t x);  // isolate it: 0x58 -> 0x08; 0 -> 0
 *     int      ctz32(uint32_t x);           // index of lowest set bit; -1 for 0
 *     int      fls32(uint32_t x);           // index of highest set bit; -1 for 0
 *     // smallest power of two >= x; 0 -> 1; returns 0 if > 2^31
 *     uint32_t next_pow2(uint32_t x);
 *
 * RULES
 *   - No __builtin_* (the checks compare against them).
 *   - fls32 in O(log 32) steps (binary search on the bit position), not a 32-step loop.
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

uint32_t lowest_set_bit(uint32_t x) {
    (void)x;
    return 0; /* TODO */
}

int ctz32(uint32_t x) {
    (void)x;
    return -1; /* TODO */
}

int fls32(uint32_t x) {
    (void)x;
    return -1; /* TODO */
}

uint32_t next_pow2(uint32_t x) {
    (void)x;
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

static void test_edge_values(void) {
    check_eq((uintmax_t)lowest_set_bit(0), 0, __LINE__);
    check_eq((uintmax_t)lowest_set_bit(0x58u), 0x08u, __LINE__);
    check_eq((uintmax_t)lowest_set_bit(0x80000000u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)ctz32(0), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)fls32(0), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)ctz32(1), 0, __LINE__);
    check_eq((uintmax_t)fls32(1), 0, __LINE__);
    check_eq((uintmax_t)fls32(0xFFFFFFFFu), 31, __LINE__);
    check_eq((uintmax_t)ctz32(0x80000000u), 31, __LINE__);
}

static void test_next_pow2_values(void) {
    check_eq((uintmax_t)next_pow2(0), 1, __LINE__);
    check_eq((uintmax_t)next_pow2(1), 1, __LINE__);
    check_eq((uintmax_t)next_pow2(3), 4, __LINE__);
    check_eq((uintmax_t)next_pow2(64), 64, __LINE__);
    check_eq((uintmax_t)next_pow2(65), 128, __LINE__);
    check_eq((uintmax_t)next_pow2(0x80000000u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)next_pow2(0x80000001u), 0, __LINE__);
}

static void test_sweep_against_builtins(void) {
    uint32_t x = 1;
    for (int i = 0; i < 200000; i++) {
        x = x * 2654435761u + 7u;
        if (x == 0u) {
            continue;
        }
        if (ctz32(x) != __builtin_ctz(x) || fls32(x) != 31 - __builtin_clz(x)) {
            check_eq((uintmax_t)ctz32(x), (uintmax_t)__builtin_ctz(x), __LINE__);
            check_eq((uintmax_t)fls32(x), (uintmax_t)(31 - __builtin_clz(x)), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("edge values", test_edge_values);
    run("next pow2 values", test_next_pow2_values);
    run("sweep against builtins", test_sweep_against_builtins);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. x & (0u - x) isolates the lowest set bit (two's complement negation, done in unsigned
 *    arithmetic).
 *
 * 2. fls32: if x >= 1u << 16, the answer is at least 16, so shift right by 16 and add 16. Repeat
 *    with 8, 4, 2, 1.
 *
 * 3. next_pow2: decrement, then smear the highest bit downwards (x |= x >> 1; x |= x >> 2; ... x
 *    |= x >> 16;), then increment. Handle 0 and values above 0x80000000 first.
 *
 * FOLLOW-UP QUESTIONS
 *   - How does FreeRTOS use configUSE_PORT_OPTIMISED_TASK_SELECTION with CLZ on Cortex-M3+?
 *   - What does __builtin_clz(0) return? (Undefined. Always guard it.)
 */
