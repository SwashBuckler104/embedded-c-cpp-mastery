/*
 * Solution 05 - Find the bug: the loop that never sees the interrupt
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O2 -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L /* sigaction, setitimer under strict -std=c17 */

#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>

/* ===================== SOLUTION ===================== */

/* EMB-EXTRA-FLAGS: -O2 */

/* Bug was: a plain int. The compiler may assume nothing else changes it
 * during the loop, so at -O2 it loaded the flag once, before the loop. An
 * object written by a signal handler (or an ISR on a single-core MCU) must be
 * volatile; sig_atomic_t is the type C guarantees to be written atomically
 * from a handler. Between threads you would use C11 atomics instead. */
static volatile sig_atomic_t g_timer_done;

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
