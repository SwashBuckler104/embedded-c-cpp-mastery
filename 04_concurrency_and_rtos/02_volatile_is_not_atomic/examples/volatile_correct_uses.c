/*
 * volatile_correct_uses.c - the two jobs volatile is really for
 *
 * volatile tells the compiler "this memory can change, or be watched, behind your back":
 * every read in the source must really read, every write must really write.
 *
 * 1. A flag set by a signal handler. On a PC, a signal handler is the closest thing to an
 *    ISR on a single core: it interrupts the main code at any point. The C standard says a
 *    handler may write a `volatile sig_atomic_t` and the interrupted code will see it.
 * 2. A hardware register. Each read must reach the device, because the device changes the
 *    value. Here a volatile global stands in for the register.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g volatile_correct_uses.c -o volatile_correct_uses && ./volatile_correct_uses
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdint.h>
#include <stdio.h>

static volatile sig_atomic_t s_tick_flag;

static void on_tick(int sig) {
    (void)sig;
    s_tick_flag = 1; /* one store of a sig_atomic_t: all a handler should do */
}

static volatile uint32_t s_fake_status_reg; /* stands in for a peripheral status register */
#define STATUS_BUSY 0x80u

int main(void) {
    printf("--- 1. A signal handler sets a flag, the main loop polls it ---\n");
    struct sigaction sa = {0};
    sa.sa_handler = on_tick;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR2, &sa, NULL) != 0) {
        printf("sigaction failed\n");
        return 1;
    }
    int handled = 0;
    for (int i = 0; i < 5; i++) {
        raise(SIGUSR2);    /* the "interrupt": raise() runs the handler before returning */
        if (s_tick_flag) { /* volatile: the compiler must re-read it every pass */
            s_tick_flag = 0;
            handled++;
        }
    }
    printf("handled = %d  (one per raise; without volatile the read could be cached)\n",
           handled);

    printf("\n--- 2. Polling a status register re-reads it every time ---\n");
    s_fake_status_reg = STATUS_BUSY;
    unsigned polls = 0;
    while ((s_fake_status_reg & STATUS_BUSY) != 0u && polls < 10u) {
        polls++;
        if (polls == 3u) {
            s_fake_status_reg = 0u; /* the "hardware" clears the busy bit */
        }
    }
    printf("polls = %u  (the loop saw the bit clear on the next read)\n", polls);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A signal handler sets a flag, the main loop polls it ---
 *   handled = 5  (one per raise; without volatile the read could be cached)
 *
 *   --- 2. Polling a status register re-reads it every time ---
 *   polls = 3  (the loop saw the bit clear on the next read)
 */
