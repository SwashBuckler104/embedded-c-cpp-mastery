/*
 * layout_for_caches.c - laying out data around cache lines: false sharing and DMA buffers
 *
 *  - Two cores (or a core and a DMA engine) writing different variables in the
 *    SAME line fight over it: false sharing. Give each writer its own line.
 *  - A DMA buffer on a core with a data cache must start on a line boundary
 *    and span whole lines, so cache maintenance never touches its neighbours.
 *  - Hot fields used together should sit together; cold fields elsewhere.
 *
 * 64 bytes is the line size of current x86-64 and most Cortex-A cores; the
 * Cortex-M7 uses 32. Code that must be portable takes the size from a
 * configuration header, not from a guess.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g layout_for_caches.c -o layout_for_caches && ./layout_for_caches
 */
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define LINE 64u
#define ROUND_UP_LINES(n) (((n) + LINE - 1u) / LINE * LINE)

/* Bad: both counters in one line; each increment by one core invalidates the
 * other core's copy of the line. */
typedef struct {
    uint32_t core0_events;
    uint32_t core1_events;
} shared_counters_t;

/* Good: one line per writer. */
typedef struct {
    alignas(LINE) uint32_t core0_events;
    alignas(LINE) uint32_t core1_events;
} padded_counters_t;

/* A DMA receive buffer: line-aligned and a whole number of lines long. */
typedef struct {
    alignas(LINE) uint8_t data[ROUND_UP_LINES(100u)];
} dma_rx_buffer_t;

_Static_assert(offsetof(padded_counters_t, core1_events) >= LINE,
               "each counter needs its own cache line");
_Static_assert(sizeof(dma_rx_buffer_t) % LINE == 0, "DMA buffers span whole lines");
_Static_assert(alignof(dma_rx_buffer_t) == LINE, "DMA buffers start on a line");

static dma_rx_buffer_t s_rx;

int main(void) {
    printf("--- 1. False sharing: two writers, one line ---\n");
    printf("shared_counters_t: core1_events at offset %zu, in line %zu  (the same line as "
           "core0_events)\n",
           offsetof(shared_counters_t, core1_events),
           offsetof(shared_counters_t, core1_events) / LINE);
    printf("padded_counters_t: core1_events at offset %zu, in line %zu  (a line of its own)\n",
           offsetof(padded_counters_t, core1_events),
           offsetof(padded_counters_t, core1_events) / LINE);
    printf("the cost: sizeof(padded_counters_t) = %zu bytes for 8 bytes of data\n",
           sizeof(padded_counters_t));

    printf("\n--- 2. A DMA buffer: line-aligned, whole lines long ---\n");
    printf("100 bytes requested -> %zu bytes reserved  (rounded up to whole lines)\n",
           sizeof s_rx.data);
    printf("address %% %u = %u  (starts on a line)\n", LINE,
           (unsigned)((uintptr_t)&s_rx % LINE));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. False sharing: two writers, one line ---
 *   shared_counters_t: core1_events at offset 4, in line 0  (the same line as core0_events)
 *   padded_counters_t: core1_events at offset 64, in line 1  (a line of its own)
 *   the cost: sizeof(padded_counters_t) = 128 bytes for 8 bytes of data
 *
 *   --- 2. A DMA buffer: line-aligned, whole lines long ---
 *   100 bytes requested -> 128 bytes reserved  (rounded up to whole lines)
 *   address % 64 = 0  (starts on a line)
 */
