/*
 * ping_pong_buffers.c - DMA fills one half of a buffer while the CPU works on the other
 *
 * Ping-pong (double) buffering. A DMA engine writes samples into half A, then half B, then
 * A again, and so on. While it fills one half, the CPU processes the other. MCUs report
 * "half complete" and "full complete" interrupts in circular DMA mode; here the engine
 * publishes a running count of finished blocks instead.
 *
 *   buffer: [ half A | half B ]
 *   block n:  DMA fills half n % 2, then filled = n + 1          (release)
 *   CPU:      waits for filled > n (acquire), processes half n % 2,
 *             then consumed = n + 1                               (release)
 *
 * This simulated engine waits until the CPU has released a half before refilling it, so
 * nothing is lost. A real engine never waits: the CPU must finish block n before the engine
 * finishes block n + 1, and the code must detect when it does not (exercise 04).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g ping_pong_buffers.c -o ping_pong_buffers && ./ping_pong_buffers
 */
#include <threads.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

enum { HALF = 64, BLOCKS = 1000 };
static int16_t s_buf[2][HALF];
static atomic_uint s_filled;   /* blocks the DMA has completed */
static atomic_uint s_consumed; /* blocks the CPU has finished with */

static int dma_engine(void *arg) {
    (void)arg;
    for (unsigned n = 0; n < BLOCKS; n++) {
        /* A half may be refilled only once the CPU is done with it (block n - 2). */
        while (n >= 2u && atomic_load_explicit(&s_consumed, memory_order_acquire) < n - 1u) {
            thrd_yield();
        }
        int16_t *half = s_buf[n % 2u];
        for (int i = 0; i < HALF; i++) {
            half[i] = (int16_t)((int)n + i); /* "ADC samples" */
        }
        atomic_store_explicit(&s_filled, n + 1u, memory_order_release); /* half/full IRQ */
    }
    return 0;
}

int main(void) {
    printf("--- 1. The CPU processes every block while DMA fills the other half ---\n");
    thrd_t dma;
    if (thrd_create(&dma, dma_engine, NULL) != thrd_success) {
        printf("thrd_create failed\n");
        return 1;
    }
    unsigned wrong = 0;
    for (unsigned n = 0; n < BLOCKS; n++) {
        while (atomic_load_explicit(&s_filled, memory_order_acquire) <= n) {
            thrd_yield(); /* on an MCU: sleep until the half/full interrupt */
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
    thrd_join(dma, NULL);
    printf("%d blocks, %u with wrong samples  (no half was overwritten while in use)\n",
           BLOCKS, wrong);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The CPU processes every block while DMA fills the other half ---
 *   1000 blocks, 0 with wrong samples  (no half was overwritten while in use)
 */
