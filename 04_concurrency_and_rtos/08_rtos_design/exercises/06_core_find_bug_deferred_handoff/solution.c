/*
 * Solution 06 - Find the bug: the receive path that drops bytes under load
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* A UART receive path split into a top half (the ISR) and a bottom half (a task).
 * Every received byte must reach handle_byte() exactly once, in order, unless the hand-off
 * buffer is full, in which case the byte is dropped and counted. */
#define RX_QUEUE_LEN 16u

/* Provided by the application (the checks). May be interrupted by uart_rx_isr. */
void handle_byte(uint8_t byte);

/* ===================== SOLUTION ===================== */

/* Bug 1 fixed: a flag holds one event; a burst of bytes between two task runs needs a queue.
 * Bug 2 fixed: clearing the flag after handling erased an interrupt that arrived during
 * handle_byte. With a queue, the ISR only advances head and the task only advances tail, so
 * nothing the ISR adds can be erased by the task.
 *
 * Single producer (ISR), single consumer (task): lock-free with acquire/release indices. On a
 * single-core MCU the orders compile to plain loads and stores plus compiler barriers. */
static uint8_t s_buf[RX_QUEUE_LEN];
static atomic_uint s_head; /* written only by the ISR */
static atomic_uint s_tail; /* written only by the task */
static atomic_uint s_overruns;

void uart_reset(void) {
    atomic_store(&s_head, 0u);
    atomic_store(&s_tail, 0u);
    atomic_store(&s_overruns, 0u);
}

void uart_rx_isr(uint8_t byte) {
    const unsigned head = atomic_load_explicit(&s_head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&s_tail, memory_order_acquire);
    if (head - tail == RX_QUEUE_LEN) {
        atomic_fetch_add_explicit(&s_overruns, 1u, memory_order_relaxed);
        return; /* never block or spin in an ISR */
    }
    s_buf[head % RX_QUEUE_LEN] = byte;
    atomic_store_explicit(&s_head, head + 1u, memory_order_release);
}

void uart_task_poll(void) {
    unsigned tail = atomic_load_explicit(&s_tail, memory_order_relaxed);
    /* Re-read head each time: bytes that arrive while we handle earlier ones are handled in
     * this same pass. */
    while (tail != atomic_load_explicit(&s_head, memory_order_acquire)) {
        const uint8_t b = s_buf[tail % RX_QUEUE_LEN];
        tail++;
        atomic_store_explicit(&s_tail, tail, memory_order_release); /* free the slot first */
        handle_byte(b);
    }
}

uint32_t uart_overruns(void) { return atomic_load(&s_overruns); }

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_one_byte(void) {
    reset_all();
    uart_rx_isr(0x41);
    uart_task_poll();
    if (!check_eq((uintmax_t)g_n, 1u, __LINE__)) return;
    check_eq((uintmax_t)g_seen[0], 0x41u, __LINE__);
    uart_task_poll(); /* nothing new */
    check_eq((uintmax_t)g_n, 1u, __LINE__);
}

static void test_a_burst_between_two_task_runs(void) {
    reset_all();
    /* At 1 Mbaud a byte arrives every 10 us; the task may not run for 50 us. */
    uart_rx_isr(1);
    uart_rx_isr(2);
    uart_rx_isr(3);
    uart_rx_isr(4);
    uart_rx_isr(5);
    uart_task_poll();
    if (!check_eq((uintmax_t)g_n, 5u, __LINE__)) return;
    const uint8_t expect[] = {1, 2, 3, 4, 5};
    check_mem(g_seen, expect, 5, __LINE__);
}

static void test_an_interrupt_during_handling_is_not_lost(void) {
    reset_all();
    g_inject_after = 1;
    g_inject_byte = 0x99;
    uart_rx_isr(0x10);
    uart_task_poll();
    uart_task_poll(); /* either pass may handle it, but it must be handled */
    if (!check_eq((uintmax_t)g_n, 2u, __LINE__)) return;
    check_eq((uintmax_t)g_seen[0], 0x10u, __LINE__);
    check_eq((uintmax_t)g_seen[1], 0x99u, __LINE__);
}

static void test_overrun_is_counted_not_silent(void) {
    reset_all();
    for (unsigned i = 0; i < RX_QUEUE_LEN + 4u; i++) {
        uart_rx_isr((uint8_t)i);
    }
    check_eq((uintmax_t)uart_overruns(), 4u, __LINE__);
    uart_task_poll();
    if (!check_eq((uintmax_t)g_n, (uintmax_t)((size_t)RX_QUEUE_LEN), __LINE__)) return;
    check_eq((uintmax_t)g_seen[0], 0u, __LINE__);
    check_eq((uintmax_t)g_seen[RX_QUEUE_LEN - 1u], (uintmax_t)(RX_QUEUE_LEN - 1u), __LINE__);
    uart_rx_isr(0xAA); /* space again after the task drained it */
    uart_task_poll();
    check_eq((uintmax_t)g_n, (uintmax_t)((size_t)RX_QUEUE_LEN + 1u), __LINE__);
}

int main(void) {
    run("one byte", test_one_byte);
    run("a burst between two task runs", test_a_burst_between_two_task_runs);
    run("an interrupt during handling is not lost", test_an_interrupt_during_handling_is_not_lost);
    run("overrun is counted not silent", test_overrun_is_counted_not_silent);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
