/*
 * volatile_correct_uses.c - what volatile IS for, on the host.
 *
 * 1. Signal handlers (the closest host analogue of an ISR on a single core):
 *    the C standard guarantees that a handler may write a
 *    `volatile sig_atomic_t` and the interrupted code will see it. raise()
 *    runs the handler synchronously, so this test is deterministic.
 * 2. Memory-mapped registers (simulated): every read must reach "hardware".
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdint.h>

#include "emb_test.h"

static volatile sig_atomic_t s_tick_flag;

static void on_tick(int sig) {
    (void)sig;
    s_tick_flag = 1; /* a single store of a sig_atomic_t: the only thing a handler should do */
}

TEST(signal_handler_sets_flag) {
    struct sigaction sa = {0};
    sa.sa_handler = on_tick;
    sigemptyset(&sa.sa_mask);
    REQUIRE(sigaction(SIGUSR2, &sa, NULL) == 0);
    int handled = 0;
    for (int i = 0; i < 5; i++) {
        raise(SIGUSR2);    /* "interrupt" */
        if (s_tick_flag) { /* main loop polls the flag */
            s_tick_flag = 0;
            handled++;
        }
    }
    CHECK_EQ(handled, 5);
}

static volatile uint32_t s_fake_status_reg;

TEST(register_poll_rereads) {
    s_fake_status_reg = 0x80u;
    uint32_t polls = 0;
    while ((s_fake_status_reg & 0x80u) != 0u && polls < 10u) {
        polls++;
        if (polls == 3u) {
            s_fake_status_reg = 0u; /* "hardware" clears the busy bit */
        }
    }
    CHECK_EQ(polls, 3u);
}
