#include <stdatomic.h>

#include "api.h"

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
