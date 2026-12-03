/*
 * Exercise 05 - core (15-20 min) - Find the bug: the loop that never sees the interrupt
 *
 * wait_for_timer arms a 5 ms timer whose interrupt handler (a SIGALRM handler stands in for an
 * ISR) sets a flag, and spins until it sees the flag. It's compiled at -O2, like release
 * firmware (see the EMB-EXTRA-FLAGS line). The checks give it a budget of billions of spins,
 * and it either returns immediately or runs out the whole budget with the flag never seen.
 *
 * Don't guess. Read the generated code:
 *
 *     gcc -O2 -S -fno-asynchronous-unwind-tables -fcf-protection=none exercise.c -o - \
 *         | sed -n '/^wait_for_timer:/,/ret/p'
 *
 * Find where (and how many times) the flag is loaded relative to the loop, explain why the
 * compiler is allowed to do that, and fix exercise.c.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O2 -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L /* sigaction, setitimer under strict -std=c17 */

#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>

/* ===================== YOUR CODE ===================== */

/* EMB-EXTRA-FLAGS: -O2 */

static int g_timer_done; /* set by the timer interrupt */

static void on_timer(int sig) {
    (void)sig;
    g_timer_done = 1; /* the "ISR" */
}

static void arm_timer_5ms(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_timer;
    sigaction(SIGALRM, &sa, NULL);
    struct itimerval t;
    memset(&t, 0, sizeof t);
    t.it_value.tv_usec = 5000;
    setitimer(ITIMER_REAL, &t, NULL);
}

/* Arms a 5 ms one-shot timer whose "interrupt" (SIGALRM handler) sets a done
 * flag, then spins until the flag is set or max_spins iterations pass.
 * Returns true if the flag was seen; *spins_used reports the iterations. */
bool wait_for_timer(uint64_t max_spins, uint64_t *spins_used) {
    g_timer_done = 0;
    arm_timer_5ms();
    uint64_t spins = 0;
    while (!g_timer_done && spins < max_spins) {
        spins++;
    }
    *spins_used = spins;
    return g_timer_done != 0;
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

static void test_sees_the_interrupt(void) {
    uint64_t spins = 0;
    /* Enough spins for many seconds: the timer fires after 5 ms. */
    check(wait_for_timer(UINT64_C(50000000000), &spins), __LINE__);
    printf("flag seen after %llu spins\n", (unsigned long long)spins);
    check(spins > 0, __LINE__);
}

static void test_times_out_when_the_budget_is_tiny(void) {
    uint64_t spins = 0;
    check(!wait_for_timer(10, &spins), __LINE__);
    check_eq((uintmax_t)spins, 10, __LINE__);
}

int main(void) {
    run("sees the interrupt", test_sees_the_interrupt);
    run("times out when the budget is tiny", test_times_out_when_the_budget_is_tiny);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Look for the instruction that reads g_timer_done. Is it inside the loop body, or before it?
 *
 * 2. Nothing in the loop writes the flag, and a signal handler isn't something the compiler sees
 *    as a writer, so it may load the value once (or delete the loop and compute the final count
 *    directly). That's legal: the program has no way to tell, unless the object is volatile.
 *
 * 3. The C standard's answer for a flag written by a signal handler is volatile sig_atomic_t. On
 *    an MCU, an ISR flag is volatile (and needs atomicity and ordering care: see module 04).
 *    Between threads, use C11 atomics, not volatile.
 */
