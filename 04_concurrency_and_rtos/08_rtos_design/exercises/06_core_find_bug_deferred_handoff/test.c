#include <stdbool.h>
#include <stddef.h>

#include "api.h"
#include "emb_test.h"

static uint8_t g_seen[64];
static size_t g_n;
static int g_inject_after; /* simulate an interrupt arriving during the Nth handle_byte call */
static uint8_t g_inject_byte;

void handle_byte(uint8_t byte) {
    if (g_n < sizeof g_seen) {
        g_seen[g_n] = byte;
    }
    g_n++;
    if (g_inject_after > 0 && (int)g_n == g_inject_after) {
        g_inject_after = 0;
        uart_rx_isr(g_inject_byte); /* the interrupt preempts the task mid-processing */
    }
}

static void reset_all(void) {
    uart_reset();
    g_n = 0;
    g_inject_after = 0;
}

TEST(one_byte) {
    reset_all();
    uart_rx_isr(0x41);
    uart_task_poll();
    REQUIRE_EQ(g_n, 1u);
    CHECK_EQ(g_seen[0], 0x41u);
    uart_task_poll(); /* nothing new */
    CHECK_EQ(g_n, 1u);
}

TEST(a_burst_between_two_task_runs) {
    reset_all();
    /* At 1 Mbaud a byte arrives every 10 us; the task may not run for 50 us. */
    uart_rx_isr(1);
    uart_rx_isr(2);
    uart_rx_isr(3);
    uart_rx_isr(4);
    uart_rx_isr(5);
    uart_task_poll();
    REQUIRE_EQ(g_n, 5u);
    const uint8_t expect[] = {1, 2, 3, 4, 5};
    CHECK_MEM(g_seen, expect, 5);
}

TEST(an_interrupt_during_handling_is_not_lost) {
    reset_all();
    g_inject_after = 1;
    g_inject_byte = 0x99;
    uart_rx_isr(0x10);
    uart_task_poll();
    uart_task_poll(); /* either pass may handle it, but it must be handled */
    REQUIRE_EQ(g_n, 2u);
    CHECK_EQ(g_seen[0], 0x10u);
    CHECK_EQ(g_seen[1], 0x99u);
}

TEST(overrun_is_counted_not_silent) {
    reset_all();
    for (unsigned i = 0; i < RX_QUEUE_LEN + 4u; i++) {
        uart_rx_isr((uint8_t)i);
    }
    CHECK_EQ(uart_overruns(), 4u);
    uart_task_poll();
    REQUIRE_EQ(g_n, (size_t)RX_QUEUE_LEN);
    CHECK_EQ(g_seen[0], 0u);
    CHECK_EQ(g_seen[RX_QUEUE_LEN - 1u], RX_QUEUE_LEN - 1u);
    uart_rx_isr(0xAA); /* space again after the task drained it */
    uart_task_poll();
    CHECK_EQ(g_n, (size_t)RX_QUEUE_LEN + 1u);
}
