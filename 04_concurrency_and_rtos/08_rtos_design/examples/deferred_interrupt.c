/*
 * deferred_interrupt.c - the ISR does the minimum, a task does the rest
 *
 * An interrupt handler should capture the data, clear the source and hand off. A task then
 * does the slow part at a priority the designer chose. The two halves:
 *
 *   ISR ("top half", a few us)             task ("bottom half")
 *   +-------------------------+            +--------------------------------+
 *   | read the data register  |   ring --> | wait on the counting semaphore |
 *   | push it into the ring   |  + count   | pop and parse one byte         |
 *   | give a counting sem.    |            | (may block, log, ...)          |
 *   +-------------------------+            +--------------------------------+
 *
 * The hand-off must COUNT: three interrupts before the task runs are three bytes, not one
 * "something happened" flag. Here a thread plays the ISR. The ring is the lock-free SPSC
 * ring from the 04 topic, as it would be between a real ISR and a task. If the ring is full
 * the ISR counts an overrun and drops the byte: an ISR never waits.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread deferred_interrupt.c -o deferred_interrupt && ./deferred_interrupt
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

enum { RING = 64, EVENTS = 5000 };
static uint8_t s_ring[RING];
static atomic_uint s_head, s_tail; /* head: written by the ISR; tail: by the task */
static sem_t s_items;
static atomic_uint s_overruns;

static void isr_rx(uint8_t byte) {
    const unsigned head = atomic_load_explicit(&s_head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&s_tail, memory_order_acquire);
    if (head - tail == RING) {
        atomic_fetch_add_explicit(&s_overruns, 1u, memory_order_relaxed); /* never block */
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

int main(void) {
    printf("--- 1. Every interrupt is accounted for ---\n");
    sem_init(&s_items, 0, 0);
    pthread_t isr;
    if (pthread_create(&isr, NULL, interrupt_source, NULL) != 0) {
        printf("pthread_create failed\n");
        return 1;
    }
    unsigned received = 0;
    unsigned out_of_order = 0;
    uint8_t expect = 0;
    while (received + atomic_load(&s_overruns) < EVENTS) {
        sem_wait(&s_items); /* one permit per byte: a burst is never collapsed into one */
        const unsigned tail = atomic_load_explicit(&s_tail, memory_order_relaxed);
        const uint8_t b = s_ring[tail % RING];
        atomic_store_explicit(&s_tail, tail + 1u, memory_order_release);
        if (atomic_load(&s_overruns) == 0u && b != expect) {
            out_of_order++; /* only meaningful while nothing was dropped */
        }
        expect = (uint8_t)(b + 1u);
        received++;
    }
    pthread_join(isr, NULL);
    const unsigned overruns = atomic_load(&s_overruns);
    printf("received + overruns = %u  (every one of the %d interrupts: processed or counted)\n",
           received + overruns, EVENTS);

    printf("\n--- 2. Bytes arrive in the order the ISR saw them ---\n");
    printf("out of order = %u  (the ring is FIFO; how many overran depends on the run)\n",
           out_of_order);
    sem_destroy(&s_items);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Every interrupt is accounted for ---
 *   received + overruns = 5000  (every one of the 5000 interrupts: processed or counted)
 *
 *   --- 2. Bytes arrive in the order the ISR saw them ---
 *   out of order = 0  (the ring is FIFO; how many overran depends on the run)
 */
