/*
 * Data layout decisions driven by cache lines.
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
 */
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

#define LINE 64u
#define ROUND_UP_LINES(n) (((n) + LINE - 1u) / LINE * LINE)

/* Bad: both counters in one line; every increment by one core invalidates the other's copy. */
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

_Static_assert(offsetof(padded_counters_t, core1_events) - offsetof(padded_counters_t, core0_events) >= LINE,
               "each counter needs its own cache line");
_Static_assert(sizeof(dma_rx_buffer_t) % LINE == 0, "DMA buffers span whole lines");
_Static_assert(alignof(dma_rx_buffer_t) == LINE, "DMA buffers start on a line");

static dma_rx_buffer_t s_rx;

TEST(layouts) {
    CHECK_EQ(offsetof(shared_counters_t, core1_events) / LINE, 0u); /* same line */
    CHECK_EQ(sizeof(padded_counters_t), 2u * LINE);                 /* the cost: 128 bytes */
    CHECK_EQ(sizeof s_rx.data, 128u);
    CHECK_EQ((uintptr_t)&s_rx % LINE, 0u);
}
