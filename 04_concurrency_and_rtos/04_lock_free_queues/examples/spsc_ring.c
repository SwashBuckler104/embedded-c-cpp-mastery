/*
 * spsc_ring.c - the single-producer single-consumer ring buffer, the
 * standard ISR -> task channel. Wait-free on both sides, no locks, no
 * interrupt masking:
 *
 *   producer (ISR) owns `head` (next slot to write)
 *   consumer (task) owns `tail` (next slot to read)
 *   each side only READS the other's index, so no read-modify-write races
 *
 * Indices run freely (never wrapped) and are masked on access; with a
 * power-of-two capacity, head - tail is the fill level even after the
 * counters overflow, and full/empty are unambiguous without a spare slot.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

#define RING_CAP 256u /* power of two */

typedef struct {
    uint32_t buf[RING_CAP];
    _Alignas(64) atomic_uint head; /* written by the producer only */
    _Alignas(64) atomic_uint tail; /* written by the consumer only; separate cache lines */
} spsc_t;

static bool spsc_push(spsc_t *q, uint32_t v) {
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed); /* own index */
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_acquire); /* slot freed? */
    if (head - tail == RING_CAP) {
        return false; /* full: an ISR would count an overrun and drop */
    }
    q->buf[head & (RING_CAP - 1u)] = v;
    atomic_store_explicit(&q->head, head + 1u, memory_order_release); /* publish the slot */
    return true;
}

static bool spsc_pop(spsc_t *q, uint32_t *out) {
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&q->head, memory_order_acquire); /* data ready? */
    if (head == tail) {
        return false;
    }
    *out = q->buf[tail & (RING_CAP - 1u)];
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_release); /* give the slot back */
    return true;
}

static spsc_t s_q;
enum { N = 500000 };

static void *uart_rx_isr(void *arg) {
    (void)arg;
    for (uint32_t v = 1; v <= N; v++) {
        while (!spsc_push(&s_q, v)) {
            sched_yield(); /* a real ISR would drop; retry keeps the test exact */
        }
    }
    return NULL;
}

TEST(isr_to_task_in_order_no_loss) {
    pthread_t isr;
    pthread_create(&isr, NULL, uart_rx_isr, NULL);
    uint32_t expect = 1;
    uint64_t sum = 0;
    int out_of_order = 0;
    while (expect <= N) {
        uint32_t v;
        if (spsc_pop(&s_q, &v)) {
            out_of_order += (v != expect);
            sum += v;
            expect++;
        }
    }
    pthread_join(isr, NULL);
    CHECK_EQ(out_of_order, 0);
    CHECK_EQ(sum, (uint64_t)N * (N + 1u) / 2u);
}

TEST(free_running_indices_survive_wraparound) {
    spsc_t *q = &s_q;
    atomic_store(&q->head, 0xFFFFFFF0u); /* counters about to overflow */
    atomic_store(&q->tail, 0xFFFFFFF0u);
    for (uint32_t i = 0; i < 40; i++) {
        CHECK(spsc_push(q, i));
        uint32_t v = 0;
        CHECK(spsc_pop(q, &v));
        CHECK_EQ(v, i);
    }
}
