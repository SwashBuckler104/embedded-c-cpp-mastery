/*
 * Solution 01 - Timeouts that survive tick-counter wrap-around
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool ticks_elapsed(uint32_t now, uint32_t start, uint32_t timeout) {
    return (uint32_t)(now - start) >= timeout; /* modular difference: wrap-safe */
}

bool tick_after(uint32_t a, uint32_t b) {
    /* a - b in [1, 2^31 - 1] means a is later; portable, no signed conversion */
    return (uint32_t)(a - b) - 1u < 0x7FFFFFFFu;
}

uint32_t ticks_until(uint32_t now, uint32_t deadline) {
    return tick_after(deadline, now) ? (uint32_t)(deadline - now) : 0u;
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
