/*
 * signal_as_interrupt.c - a POSIX signal as a stand-in for an interrupt on a PC
 *
 * A signal arrives asynchronously, runs a handler on top of whatever the
 * program was doing, and returns: the closest thing to an interrupt on a PC.
 * sigprocmask() plays the role of PRIMASK (masking interrupts) around
 * critical sections.
 *
 * The rules carry over directly:
 *   - the handler does the minimum: capture data, set a flag, return;
 *   - shared flags are volatile sig_atomic_t (C's guarantee for handlers);
 *   - anything longer is deferred to the main loop;
 *   - a read-modify-write shared with the handler runs with it masked.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g signal_as_interrupt.c -o signal_as_interrupt && ./signal_as_interrupt
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdint.h>
#include <stdio.h>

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

int main(void) {
    printf("--- 1. The handler only sets a flag; the main loop does the work ---\n");
    struct sigaction sa = {0};
    sa.sa_handler = uart_rx_isr;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR1, &sa, NULL) != 0) {
        return 1;
    }
    main_loop_step();
    printf("before the \"interrupt\": processed %u bytes\n", g_processed);
    raise(SIGUSR1); /* the "interrupt" arrives */
    main_loop_step();
    printf("after it:               processed %u byte, flag back to %d\n", g_processed,
           (int)g_rx_ready);

    printf("\n--- 2. A masked interrupt stays pending until unmasked ---\n");
    sigset_t block, old, pending;
    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    sigprocmask(SIG_BLOCK, &block, &old);
    g_rx_ready = 0;
    raise(SIGUSR1); /* arrives while masked */
    sigpending(&pending);
    printf("while masked: handler ran? %s; pending? %s   (like a pending bit in the NVIC)\n",
           g_rx_ready ? "yes" : "no", sigismember(&pending, SIGUSR1) ? "yes" : "no");
    sigprocmask(SIG_SETMASK, &old, NULL); /* unmasking delivers it */
    printf("after unmasking: handler ran? %s\n", g_rx_ready ? "yes" : "no");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The handler only sets a flag; the main loop does the work ---
 *   before the "interrupt": processed 0 bytes
 *   after it:               processed 1 byte, flag back to 0
 *
 *   --- 2. A masked interrupt stays pending until unmasked ---
 *   while masked: handler ran? no; pending? yes   (like a pending bit in the NVIC)
 *   after unmasking: handler ran? yes
 */
