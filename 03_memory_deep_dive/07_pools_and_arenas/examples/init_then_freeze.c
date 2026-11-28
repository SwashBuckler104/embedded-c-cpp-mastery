/*
 * init_then_freeze.c - a common rule in safety-oriented firmware: dynamic
 * allocation is allowed only during initialisation (sizing buffers from a
 * configuration), then the heap is frozen. Any later allocation attempt is a
 * design error that must be loud, not a silent fragmentation risk.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

static _Alignas(8) uint8_t s_init_heap[2048];
static size_t s_used;
static bool s_frozen;
static unsigned s_violations;

static void *init_alloc(size_t size) {
    if (s_frozen) {
        s_violations++; /* on target: assert / fault handler / error log */
        return NULL;
    }
    size = (size + 7u) & ~(size_t)7u;
    if (size > sizeof s_init_heap - s_used) {
        return NULL;
    }
    void *p = &s_init_heap[s_used];
    s_used += size;
    return p;
}

static void heap_freeze(void) { s_frozen = true; }

TEST(allocate_at_init_then_freeze) {
    const unsigned num_sensors = 6; /* from configuration, known at boot */
    int16_t *samples = init_alloc(num_sensors * 32u * sizeof(int16_t));
    REQUIRE(samples != NULL);
    heap_freeze(); /* end of initialisation */
    CHECK(init_alloc(16) == NULL);
    CHECK_EQ(s_violations, 1u);
    samples[num_sensors * 32u - 1u] = 42; /* the init-time buffer stays valid forever */
    CHECK_EQ(samples[num_sensors * 32u - 1u], 42);
}
