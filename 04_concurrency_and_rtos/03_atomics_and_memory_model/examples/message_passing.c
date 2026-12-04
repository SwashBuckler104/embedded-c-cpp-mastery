/*
 * message_passing.c - publish data with a release store, read it after an acquire load
 *
 * The most important memory-ordering pattern. The producer fills a buffer with ordinary
 * stores, then sets a flag with a RELEASE store. The consumer reads the flag with an ACQUIRE
 * load. If the consumer sees the flag set, it is guaranteed to see every write the producer
 * made before setting it:
 *
 *   producer                          consumer
 *   block[0..63] = r   (plain)
 *   full = 1           (release) ---> if (full == 1)  (acquire)
 *                                         read block[0..63]  (sees r, never older data)
 *
 * On x86 this costs nothing extra (plain MOVs). On a multicore ARM it adds a DMB barrier.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread message_passing.c -o message_passing && ./message_passing
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

enum { BLOCK = 64, ROUNDS = 2000 };
static uint16_t s_block[BLOCK]; /* plain data, published by the flag */
static atomic_int s_full;       /* 0 = empty (consumer gave it back), 1 = full */

/* Stands in for a DMA-complete interrupt that fills the block over and over. */
static void *producer(void *arg) {
    (void)arg;
    for (int r = 1; r <= ROUNDS; r++) {
        while (atomic_load_explicit(&s_full, memory_order_acquire) != 0) {
            sched_yield(); /* wait until the consumer hands the block back */
        }
        for (int i = 0; i < BLOCK; i++) {
            s_block[i] = (uint16_t)r;
        }
        atomic_store_explicit(&s_full, 1, memory_order_release); /* publish */
    }
    return NULL;
}

int main(void) {
    printf("--- 1. The consumer always sees a complete block ---\n");
    pthread_t t;
    if (pthread_create(&t, NULL, producer, NULL) != 0) {
        printf("pthread_create failed\n");
        return 1;
    }
    int torn = 0;
    for (int r = 1; r <= ROUNDS;) {
        if (atomic_load_explicit(&s_full, memory_order_acquire) == 1) {
            uint32_t sum = 0;
            for (int i = 0; i < BLOCK; i++) {
                sum += s_block[i];
            }
            if (sum != (uint32_t)r * BLOCK) {
                torn++;
            }
            atomic_store_explicit(&s_full, 0, memory_order_release); /* hand the block back */
            r++;
        } else {
            sched_yield();
        }
    }
    pthread_join(t, NULL);
    printf("%d rounds, torn blocks = %d  (acquire saw every store made before release)\n",
           ROUNDS, torn);

    printf("\n--- 2. The flag also hands the block back ---\n");
    printf("the producer waits for full == 0 with acquire, so it never overwrites a block\n");
    printf("the consumer is still reading  (ownership moves both ways through one flag)\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The consumer always sees a complete block ---
 *   2000 rounds, torn blocks = 0  (acquire saw every store made before release)
 *
 *   --- 2. The flag also hands the block back ---
 *   the producer waits for full == 0 with acquire, so it never overwrites a block
 *   the consumer is still reading  (ownership moves both ways through one flag)
 */
