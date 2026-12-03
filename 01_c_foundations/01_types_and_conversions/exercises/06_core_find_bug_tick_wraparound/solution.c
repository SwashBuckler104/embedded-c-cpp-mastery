/*
 * Solution 06 - Find the bug: the timeout that fails after 49.7 days
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool timed_out(uint32_t now, uint32_t start, uint32_t timeout_ms) {
    /* Bug was: comparing absolute ticks. start + timeout wraps to a small
     * deadline (instant timeout), and a now that wrapped past 0 compares
     * below an unwrapped deadline (never times out). Elapsed time computed
     * modulo 2^32 is correct across the wrap. */
    uint32_t elapsed = now - start;
    return elapsed >= timeout_ms;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
