/*
 * signal_as_interrupt.c - on a host, a POSIX signal is the closest thing to
 * an interrupt: it arrives asynchronously, runs a handler on top of whatever
 * the program was doing, and returns. sigprocmask() plays the role of PRIMASK
 * (mask interrupts) around critical sections.
 *
 * The rules carry over directly:
 *   - the handler does the minimum: capture data, set a flag, return;
 *   - shared flags are volatile sig_atomic_t (C's guarantee for handlers);
 *   - anything longer is deferred to the main loop;
 *   - a read-modify-write shared with the handler runs with it masked.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdint.h>

#include "emb_test.h"

static volatile sig_atomic_t g_rx_ready; /* set by the "ISR" */
static volatile sig_atomic_t g_rx_byte;
static unsigned g_processed;             /* main loop only */

static void uart_rx_isr(int sig) {
    (void)sig;
    g_rx_byte = 0x41; /* "read DR" */
    g_rx_ready = 1;   /* defer the rest */
}

static void main_loop_step(void) {
    if (g_rx_ready) {
        /* Mask the "interrupt" while consuming the shared state, so the
         * flag and the byte are taken as a consistent pair. */
        sigset_t block, old;
        sigemptyset(&block);
        sigaddset(&block, SIGUSR1);
        sigprocmask(SIG_BLOCK, &block, &old); /* like __disable_irq() */
        int byte = g_rx_byte;
        g_rx_ready = 0;
        sigprocmask(SIG_SETMASK, &old, NULL); /* restore, don't blindly enable */
        if (byte == 0x41) {
            g_processed++;
        }
    }
}

TEST(handler_defers_work_to_the_main_loop) {
    struct sigaction sa = {0};
    sa.sa_handler = uart_rx_isr;
    sigemptyset(&sa.sa_mask);
    REQUIRE(sigaction(SIGUSR1, &sa, NULL) == 0);
    main_loop_step();
    CHECK_EQ(g_processed, 0);
    raise(SIGUSR1); /* the "interrupt" */
    main_loop_step();
    CHECK_EQ(g_processed, 1);
    CHECK_EQ(g_rx_ready, 0);
}

TEST(a_masked_interrupt_stays_pending) {
    sigset_t block, old, pending;
    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    sigprocmask(SIG_BLOCK, &block, &old);
    g_rx_ready = 0;
    raise(SIGUSR1);           /* arrives while masked */
    CHECK_EQ(g_rx_ready, 0);  /* handler hasn't run */
    sigpending(&pending);
    CHECK(sigismember(&pending, SIGUSR1)); /* like a pending bit in the NVIC */
    sigprocmask(SIG_SETMASK, &old, NULL);  /* unmasking delivers it */
    CHECK_EQ(g_rx_ready, 1);
}
