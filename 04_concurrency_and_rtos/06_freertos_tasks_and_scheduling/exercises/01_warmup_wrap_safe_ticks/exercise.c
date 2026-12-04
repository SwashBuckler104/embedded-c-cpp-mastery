/*
 * Exercise 01 - warm-up (10 min) - Timeouts that survive tick-counter wrap-around
 *
 * Every RTOS and super-loop keeps a 32-bit tick counter. At 1 kHz it wraps after 49.7 days,
 * which is exactly the kind of uptime that ships. Code that compares absolute tick values (if
 * (now >= deadline)) breaks at the wrap. Code that compares differences in unsigned arithmetic
 * doesn't.
 *
 *     // true once at least timeout ticks have passed since start (wrap-safe).
 *     bool ticks_elapsed(uint32_t now, uint32_t start, uint32_t timeout);
 *     // true if a is later than b, assuming they are less than 2^31 ticks apart.
 *     bool tick_after(uint32_t a, uint32_t b);
 *     // Ticks remaining until deadline (0 if it has passed), wrap-safe.
 *     uint32_t ticks_until(uint32_t now, uint32_t deadline);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

bool ticks_elapsed(uint32_t now, uint32_t start, uint32_t timeout) {
    return now >= start + timeout; /* TODO: breaks at the 2^32 wrap */
}

bool tick_after(uint32_t a, uint32_t b) {
    return a > b; /* TODO */
}

uint32_t ticks_until(uint32_t now, uint32_t deadline) {
    return (deadline > now) ? deadline - now : 0u; /* TODO */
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

static void test_elapsed_across_wrap(void) {
    check(!ticks_elapsed(100, 50, 100), __LINE__);
    check(ticks_elapsed(150, 50, 100), __LINE__);
    check(!ticks_elapsed(0x00000010u, 0xFFFFFFF0u, 0x30u), __LINE__); /* 0x20 elapsed */
    check(ticks_elapsed(0x00000020u, 0xFFFFFFF0u, 0x30u), __LINE__);  /* exactly 0x30 */
    check(ticks_elapsed(5u, 5u, 0u), __LINE__);
}

static void test_after_across_wrap(void) {
    check(tick_after(10, 5), __LINE__);
    check(!tick_after(5, 10), __LINE__);
    check(!tick_after(7, 7), __LINE__);
    check(tick_after(0x00000005u, 0xFFFFFFFBu), __LINE__); /* 10 ticks later, after the wrap */
    check(!tick_after(0xFFFFFFFBu, 0x00000005u), __LINE__);
}

static void test_until_across_wrap(void) {
    check_eq((uintmax_t)ticks_until(100, 150), 50, __LINE__);
    check_eq((uintmax_t)ticks_until(150, 100), 0, __LINE__);
    check_eq((uintmax_t)ticks_until(0xFFFFFFF0u, 0x00000010u), 0x20, __LINE__);
    /* deadline passed before the wrap */
    check_eq((uintmax_t)ticks_until(0x00000010u, 0xFFFFFFF0u), 0, __LINE__);
}

int main(void) {
    run("elapsed across wrap", test_elapsed_across_wrap);
    run("after across wrap", test_after_across_wrap);
    run("until across wrap", test_until_across_wrap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. now - start is the elapsed time even when now has wrapped past zero, because unsigned
 *    subtraction is modular.
 *
 * 2. tick_after(a, b): (int32_t)(a - b) > 0. Converting the difference to signed interprets it as
 *    "within ±2^31". (That conversion is implementation-defined, and GCC/Clang wrap. The fully
 *    portable form is (a - b) - 1u < 0x7FFFFFFFu.)
 *
 * 3. ticks_until: if the deadline is after now, return deadline - now, else 0.
 */
