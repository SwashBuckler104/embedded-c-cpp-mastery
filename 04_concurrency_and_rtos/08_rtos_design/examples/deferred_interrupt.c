/*
 * Deferred interrupt processing: the ISR does the minimum (capture the data,
 * clear the source, hand off) and a task does the rest at a known priority.
 *
 *   ISR (top half, ~1-5 us)                 task (bottom half)
 *   ┌──────────────────────────┐            ┌──────────────────────────────┐
 *   │ read data register       │  ring  ──► │ wait on semaphore / notify    │
 *   │ push to SPSC ring        │  + count   │ pop and parse every byte      │
 *   │ give counting semaphore  │            │ (may block, log, allocate...) │
 *   └──────────────────────────┘            └──────────────────────────────┘
 *
 * The hand-off must COUNT: three interrupts before the task runs are three
 * items, not one flag. Here a thread plays the ISR; the ring is lock-free
 * (single producer, single consumer) as it would be between an ISR and a task.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdint.h>

#include "emb_test.h"

enum { RING = 64, EVENTS = 5000 };
static uint8_t s_ring[RING];
static atomic_uint s_head, s_tail; /* head: written by the ISR; tail: by the task */
static sem_t s_items;
static atomic_uint s_overruns;

static void isr_rx(uint8_t byte) {
    const unsigned head = atomic_load_explicit(&s_head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&s_tail, memory_order_acquire);
    if (head - tail == RING) {
        atomic_fetch_add_explicit(&s_overruns, 1u, memory_order_relaxed); /* count, never block */
        return;
    }
    s_ring[head % RING] = byte;
    atomic_store_explicit(&s_head, head + 1u, memory_order_release);
    sem_post(&s_items); /* xSemaphoreGiveFromISR / vTaskNotifyGiveFromISR on an RTOS */
}

static void *interrupt_source(void *arg) {
    (void)arg;
    for (unsigned i = 0; i < EVENTS; i++) {
        isr_rx((uint8_t)(i & 0xFFu));
        if (i % 32u == 0u) {
            sched_yield(); /* let the task fall behind and catch up in bursts */
        }
    }
    return NULL;
}

TEST(every_byte_reaches_the_task_in_order) {
    REQUIRE(sem_init(&s_items, 0, 0) == 0);
    pthread_t isr;
    pthread_create(&isr, NULL, interrupt_source, NULL);
    unsigned received = 0, out_of_order = 0;
    uint8_t expect = 0;
    while (received + atomic_load(&s_overruns) < EVENTS) {
        sem_wait(&s_items); /* one permit per byte: bursts are never collapsed */
        const unsigned tail = atomic_load_explicit(&s_tail, memory_order_relaxed);
        const uint8_t b = s_ring[tail % RING];
        atomic_store_explicit(&s_tail, tail + 1u, memory_order_release);
        if (atomic_load(&s_overruns) == 0u && b != expect) {
            out_of_order++;
        }
        expect = (uint8_t)(b + 1u);
        received++;
    }
    pthread_join(isr, NULL);
    CHECK_EQ(received + atomic_load(&s_overruns), (unsigned)EVENTS);
    CHECK_EQ(out_of_order, 0u);
    sem_destroy(&s_items);
}
