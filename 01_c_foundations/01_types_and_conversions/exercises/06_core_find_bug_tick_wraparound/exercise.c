/*
 * Exercise 06 - core (15 min) - Find the bug: the timeout that fails after 49.7 days
 *
 * A 1 kHz system tick counter is a free-running uint32_t that wraps from 0xFFFFFFFF to 0 every
 * 2^32 ms, about 49.7 days. Drivers use timed_out() to implement timeouts:
 *
 *      tick:  ... 0xFFFFFFF0  0xFFFFFFFF  0x00000000  0x0000000F ...
 *                      start                              now      (elapsed: 31 ms)
 *
 *     // start: tick when the operation began; timeout_ms: allowed duration (< 2^31 ms).
 *     // True once at least timeout_ms ticks have elapsed since start.
 *     bool timed_out(uint32_t now, uint32_t start, uint32_t timeout_ms);
 *
 * The function in exercise.c passed every bench test. A unit in the field locks up when a
 * timeout spans the wrap: one operation never times out, and another times out immediately. Fix
 * it.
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

bool timed_out(uint32_t now, uint32_t start, uint32_t timeout_ms) {
    uint32_t deadline = start + timeout_ms;
    return now >= deadline;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_no_wrap(void) {
    check(!timed_out(1000, 1000, 50), __LINE__);
    check(!timed_out(1049, 1000, 50), __LINE__);
    check(timed_out(1050, 1000, 50), __LINE__);
    check(timed_out(5000, 1000, 50), __LINE__);
}

static void test_deadline_wraps_but_now_has_not(void) {
    /* start near the top: start + timeout wraps to 0x0E. */
    uint32_t start = 0xFFFFFFF0u;
    check(!timed_out(0xFFFFFFF5u, start, 30), __LINE__); /* 5 ms elapsed */
    check(!timed_out(0xFFFFFFFFu, start, 30), __LINE__); /* 15 ms */
}

static void test_both_wrap(void) {
    uint32_t start = 0xFFFFFFF0u;
    check(!timed_out(0x00000005u, start, 30), __LINE__); /* 21 ms */
    check(timed_out(0x0000000Eu, start, 30), __LINE__);  /* 30 ms */
    check(timed_out(0x00000100u, start, 30), __LINE__);
}

static void test_start_before_wrap_long_timeout(void) {
    uint32_t start = 0x80000000u;
    check(!timed_out(0xFFFFFFFEu, start, 0x7FFFFFFFu), __LINE__); /* one tick short */
    check(timed_out(0x7FFFFFFFu, start, 0x7FFFFFFFu), __LINE__);
}

static void test_zero_timeout_is_immediate(void) { check(timed_out(42, 42, 0), __LINE__); }

int main(void) {
    run("no wrap", test_no_wrap);
    run("deadline wraps but now has not", test_deadline_wraps_but_now_has_not);
    run("both wrap", test_both_wrap);
    run("start before wrap long timeout", test_start_before_wrap_long_timeout);
    run("zero timeout is immediate", test_zero_timeout_is_immediate);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What is start + timeout_ms when start is close to 0xFFFFFFFF?
 *
 * 2. Unsigned subtraction is arithmetic modulo 2^32, so now - start is the correct elapsed time
 *    even across the wrap (as long as the real elapsed time is below 2^32).
 *
 * 3. Compare durations, never absolute times: now - start >= timeout_ms. The same rule applies to
 *    any wrapping counter: sequence numbers, timer captures, ring-buffer indices.
 */
