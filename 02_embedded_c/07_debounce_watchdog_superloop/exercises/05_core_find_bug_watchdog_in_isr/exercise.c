/*
 * Exercise 05 - core (10-15 min) - Find the bug: the watchdog that never bites
 *
 * A field unit froze: its main loop was stuck spinning on a sensor that had died, and it stayed
 * frozen for hours. It has a hardware watchdog with a 500 ms timeout, which should have reset
 * it.
 *
 *     void tick_isr(void);              // 1 kHz timer interrupt
 *     void main_loop_iteration(void);   // one pass of the background loop, normally every few ms
 *
 * The watchdog is kicked through hw_watchdog_kick() (provided in the CHECKS section). The
 * checks run the
 * system normally, then stops calling main_loop_iteration for two seconds of ticks, simulating
 * the hang, and expects the kicks to stop. Find the design bug in exercise.c and fix it.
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

/* Provided in the CHECKS section below. */
void hw_watchdog_kick(void);

/* ===================== YOUR CODE ===================== */

static volatile uint32_t s_ticks;

void tick_isr(void) {
    s_ticks++;
    if (s_ticks % 100u == 0u) {
        hw_watchdog_kick(); /* "kick it from somewhere reliable" */
    }
}

void main_loop_iteration(void) {
    /* read sensors, run control, talk to the ground station ... */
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

static unsigned g_kicks;
void hw_watchdog_kick(void) { g_kicks++; }

static void test_normal_operation_keeps_the_watchdog_fed(void) {
    g_kicks = 0;
    for (int ms = 0; ms < 1000; ms++) {
        tick_isr();
        if (ms % 3 == 0) {
            main_loop_iteration();
        }
    }
    check(g_kicks >= 9, __LINE__); /* every 100 ms */
}

static void test_a_hung_main_loop_stops_the_kicks(void) {
    for (int ms = 0; ms < 300; ms++) { /* healthy for a while */
        tick_isr();
        main_loop_iteration();
    }
    g_kicks = 0;
    for (int ms = 0; ms < 2000; ms++) {
        tick_isr(); /* interrupts keep running; the main loop is stuck */
    }
    check(g_kicks <= 1, __LINE__); /* at most one kick from the last proof of life */
}

int main(void) {
    run("normal operation keeps the watchdog fed", test_normal_operation_keeps_the_watchdog_fed);
    run("a hung main loop stops the kicks", test_a_hung_main_loop_stops_the_kicks);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Which context kicks the watchdog, and does that context keep running when the main loop
 *    hangs?
 *
 * 2. The timer interrupt keeps firing no matter what the main loop does. Kicking from it proves
 *    only that interrupts work.
 *
 * 3. Make the kick depend on proof of life from the main loop: the loop sets a volatile flag every
 *    pass, and the tick ISR kicks (every 100 ms) only if the flag was set since the last kick,
 *    then clears it. Or kick from the main loop itself.
 */
