/*
 * Exercise 04 - core (15 min) - Find the bug: the tick counter that never moves
 *
 * A SysTick interrupt increments a millisecond counter, and the application
 * reads it for timeouts. The counter is declared in a shared header. The ISR
 * definitely runs (a breakpoint in it hits), yet app_uptime_ms() always
 * returns 0. Everything compiles and links without a single warning.
 *
 * This exercise is several files, because the bug is about how files are
 * linked together:
 *   api.h        the two functions the rest of the firmware uses (don't change)
 *   tick.h       the shared header
 *   tick_isr.c   the interrupt handler, systick_handler()
 *   app.c        the application side, app_uptime_ms()
 *   main.c       this file: the checks
 *
 * TASK
 *   Find the bug and fix it. You may change tick.h, tick_isr.c and app.c.
 *
 * BUILD AND RUN (from this folder: all the .c files together)
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined *.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with ../solution/.
 *   Stuck? Hints are at the bottom of this file.
 */
#include <stdint.h>
#include <stdio.h>

#include "api.h"

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. How many g_ticks objects exist in the final program? Count the .c files
 *    that include tick.h.
 *
 * 2. static at file scope means "a private copy for this .c file". A header
 *    pasted into two .c files makes two private copies.
 *
 * 3. The header should DECLARE the counter (extern volatile uint32_t g_ticks;)
 *    and exactly one .c file should DEFINE it. Even better: keep it static in
 *    tick_isr.c and export an accessor function instead of the variable.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why doesn't the linker complain? (Two internal-linkage objects never clash.)
 *   - Without static, and with the definition left in the header, what does GCC 10 or
 *     newer report, and why did older GCC accept it? (-fno-common became the default in
 *     GCC 10, so you now get a "multiple definition" link error.)
 *   - On a 32-bit MCU, is reading a volatile uint32_t written by an ISR safe without a
 *     critical section? Is incrementing it from two ISRs safe?
 */
