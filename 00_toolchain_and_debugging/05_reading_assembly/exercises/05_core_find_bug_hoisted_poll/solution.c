/* EMB-COMPILE-OPTIONS: -O2 */
#define _POSIX_C_SOURCE 200809L /* sigaction, setitimer under strict -std=c17 */
#include <signal.h>
#include <string.h>
#include <sys/time.h>

#include "api.h"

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

