/*
 * Ping-pong (double) buffering: a DMA engine fills one half of a buffer while
 * the CPU processes the other. The engine reports "half complete" and "full
 * complete" (circular DMA mode on most MCUs); here it publishes a running
 * block count instead.
 *
 *   buffer: [ half A | half B ]     DMA writes A, B, A, B, ...
 *
 *   block n:  DMA fills half (n % 2), then publishes filled = n + 1 (release)
 *   CPU:      waits until filled > n (acquire), processes half (n % 2), then
 *             publishes consumed = n + 1 (release)
 *
 * Here the DMA engine is a thread that waits until the CPU has released a half
 * before refilling it, so nothing is lost. A real engine never waits: the CPU
 * must finish block n before the engine finishes block n + 1, and the code has
 * to detect when it doesn't (exercise 04).
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>

#include "emb_test.h"

enum { HALF = 64, BLOCKS = 1000 };
static int16_t s_buf[2][HALF];
static atomic_uint s_filled;   /* blocks the DMA has completed */
static atomic_uint s_consumed; /* blocks the CPU has finished with */

static void *dma_engine(void *arg) {
    (void)arg;
    for (unsigned n = 0; n < BLOCKS; n++) {
        /* A half may be refilled only once the CPU is done with it (block n - 2). */
        while (n >= 2u && atomic_load_explicit(&s_consumed, memory_order_acquire) < n - 1u) {
            sched_yield();
        }
        int16_t *half = s_buf[n % 2u];
        for (int i = 0; i < HALF; i++) {
            half[i] = (int16_t)((int)n + i); /* "ADC samples" */
        }
        atomic_store_explicit(&s_filled, n + 1u, memory_order_release); /* half/full IRQ */
    }
    return NULL;
}

TEST(cpu_processes_every_block_while_dma_fills_the_other_half) {
    pthread_t dma;
    pthread_create(&dma, NULL, dma_engine, NULL);
    unsigned wrong = 0;
    for (unsigned n = 0; n < BLOCKS; n++) {
        while (atomic_load_explicit(&s_filled, memory_order_acquire) <= n) {
            sched_yield();
        }
        const int16_t *half = s_buf[n % 2u];
        int32_t sum = 0;
        for (int i = 0; i < HALF; i++) {
            sum += half[i];
        }
        if (sum != (int32_t)n * HALF + HALF * (HALF - 1) / 2) {
            wrong++;
        }
        atomic_store_explicit(&s_consumed, n + 1u, memory_order_release);
    }
    pthread_join(dma, NULL);
    CHECK_EQ(wrong, 0u);
}
