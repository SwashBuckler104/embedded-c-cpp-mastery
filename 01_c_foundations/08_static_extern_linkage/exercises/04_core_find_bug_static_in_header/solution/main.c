/*
 * Solution 04 - Find the bug: the tick counter that never moves
 *
 * BUILD AND RUN (from this folder: all the .c files together)
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined *.c -o solution && ./solution
 *
 * The bug: tick.h defined "static volatile uint32_t g_ticks;". static at file
 * scope gives internal linkage, so tick_isr.c and app.c each got their OWN
 * private g_ticks. The ISR incremented one copy; the application read the
 * other, which stayed 0. Nothing clashes at link time, so there is no warning.
 *
 * The fix: tick_isr.c owns the one counter (still static, so nobody else can
 * write it) and exports a read accessor, tick_now(), declared in tick.h.
 */
#include <stdint.h>
#include <stdio.h>

#include "api.h"

/* ============ CHECKS ((same as exercise\/main.c)) ============ */

static int failures = 0;

static void check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %ju, expected %ju\n", line, got, want);
        failures++;
    }
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_uptime_follows_ticks(void) {
    const uint32_t start = app_uptime_ms();
    for (int i = 0; i < 25; i++) {
        systick_handler(); /* pretend 25 SysTick interrupts happened */
    }
    check_eq((uintmax_t)(app_uptime_ms() - start), 25, __LINE__);
}

int main(void) {
    run("uptime follows ticks", test_uptime_follows_ticks);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
