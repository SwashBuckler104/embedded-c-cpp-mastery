/*
 * message_passing.c - the most important memory-ordering pattern:
 *
 *   producer: write payload (plain stores) ; flag.store(1, release)
 *   consumer: if (flag.load(acquire) == 1) read payload (plain loads)
 *
 * If the acquire load reads the value the release store wrote, every write
 * before the release happens-before every read after the acquire. That is
 * the whole contract; it costs nothing on x86 (plain MOVs) and a DMB on
 * ARMv7/ARMv8 multicore.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>

#include "emb_test.h"

enum { BLOCK = 64, ROUNDS = 2000 };
static uint16_t s_block[BLOCK];  /* plain data, published by the flag */
static atomic_int s_full;        /* 0 = empty, 1 = full */

static void *dma_complete_isr(void *arg) {
    (void)arg;
    for (int r = 1; r <= ROUNDS; r++) {
        while (atomic_load_explicit(&s_full, memory_order_acquire) != 0) {
            sched_yield(); /* wait until the consumer released the block */
        }
        for (int i = 0; i < BLOCK; i++) {
            s_block[i] = (uint16_t)r;
        }
        atomic_store_explicit(&s_full, 1, memory_order_release); /* publish */
    }
    return NULL;
}

TEST(acquire_sees_everything_before_release) {
    pthread_t t;
    pthread_create(&t, NULL, dma_complete_isr, NULL);
    int corrupted = 0;
    for (int r = 1; r <= ROUNDS;) {
        if (atomic_load_explicit(&s_full, memory_order_acquire) == 1) {
            uint32_t sum = 0;
            for (int i = 0; i < BLOCK; i++) {
                sum += s_block[i];
            }
            corrupted += (sum != (uint32_t)r * BLOCK);
            atomic_store_explicit(&s_full, 0, memory_order_release); /* hand the block back */
            r++;
        } else {
            sched_yield();
        }
    }
    pthread_join(t, NULL);
    CHECK_EQ(corrupted, 0);
}
