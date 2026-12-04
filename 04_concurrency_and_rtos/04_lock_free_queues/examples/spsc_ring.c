/*
 * spsc_ring.c - the lock-free ring buffer every ISR-to-task channel is built on
 *
 * Single producer, single consumer (SPSC). Each side owns one index and only reads the
 * other's, so no index is ever written by two sides and no lock is needed:
 *
 *   buf:  [ . . D D D D . . ]      D = data waiting
 *               ^tail   ^head
 *   producer (ISR)  writes buf[head], then head++   (release: publishes the slot)
 *   consumer (task) reads  buf[tail], then tail++   (release: frees the slot)
 *
 * The indices run freely and are masked (& (CAP - 1)) on access. With a power-of-two
 * capacity, head - tail is the fill level even after the counters overflow, so full
 * (head - tail == CAP) and empty (head == tail) never look the same.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread spsc_ring.c -o spsc_ring && ./spsc_ring
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define RING_CAP 256u /* power of two */

typedef struct {
    uint32_t buf[RING_CAP];
    _Alignas(64) atomic_uint head; /* written by the producer only */
    _Alignas(64) atomic_uint tail; /* written by the consumer only, on its own cache line */
} spsc_t;

static bool spsc_push(spsc_t *q, uint32_t v) {
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed); /* own index */
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_acquire); /* slot free? */
    if (head - tail == RING_CAP) {
        return false; /* full: an ISR would count an overrun and drop the byte */
    }
    q->buf[head & (RING_CAP - 1u)] = v;
    atomic_store_explicit(&q->head, head + 1u, memory_order_release); /* publish the slot */
    return true;
}

static bool spsc_pop(spsc_t *q, uint32_t *out) {
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&q->head, memory_order_acquire); /* data? */
    if (head == tail) {
        return false;
    }
    *out = q->buf[tail & (RING_CAP - 1u)];
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_release); /* give the slot back */
    return true;
}

static spsc_t s_q;
enum { N = 500000 };

/* A thread standing in for a UART receive interrupt. */
static void *uart_rx_isr(void *arg) {
    (void)arg;
    for (uint32_t v = 1; v <= N; v++) {
        while (!spsc_push(&s_q, v)) {
            sched_yield(); /* a real ISR would drop; retrying keeps the count exact here */
        }
    }
    return NULL;
}

int main(void) {
    printf("--- 1. 500000 values from the \"ISR\" thread arrive in order ---\n");
    pthread_t isr;
    if (pthread_create(&isr, NULL, uart_rx_isr, NULL) != 0) {
        printf("pthread_create failed\n");
        return 1;
    }
    uint32_t expect = 1;
    unsigned out_of_order = 0;
    while (expect <= N) {
        uint32_t v;
        if (spsc_pop(&s_q, &v)) {
            if (v != expect) {
                out_of_order++;
            }
            expect++;
        }
    }
    pthread_join(isr, NULL);
    printf("received %u values, %u out of order  (no lock, no lost data)\n", expect - 1,
           out_of_order);

    printf("\n--- 2. Full and empty, even when the indices overflow ---\n");
    atomic_store(&s_q.head, 0xFFFFFFF0u); /* 16 steps before both counters wrap to 0 */
    atomic_store(&s_q.tail, 0xFFFFFFF0u);
    unsigned pushed = 0;
    while (spsc_push(&s_q, pushed)) {
        pushed++;
    }
    const unsigned head = atomic_load(&s_q.head);
    printf("pushed %u before full  (head wrapped to %u; head - tail is still %u)\n", pushed,
           head, head - atomic_load(&s_q.tail));
    unsigned popped = 0;
    unsigned wrong = 0;
    uint32_t v;
    while (spsc_pop(&s_q, &v)) {
        if (v != popped) {
            wrong++;
        }
        popped++;
    }
    printf("popped %u before empty, %u wrong  (FIFO order kept across the wrap)\n", popped,
           wrong);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. 500000 values from the "ISR" thread arrive in order ---
 *   received 500000 values, 0 out of order  (no lock, no lost data)
 *
 *   --- 2. Full and empty, even when the indices overflow ---
 *   pushed 256 before full  (head wrapped to 240; head - tail is still 256)
 *   popped 256 before empty, 0 wrong  (FIFO order kept across the wrap)
 */
