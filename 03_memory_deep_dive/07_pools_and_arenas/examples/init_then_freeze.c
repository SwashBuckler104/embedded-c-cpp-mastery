/*
 * init_then_freeze.c - allocate only during initialisation, then freeze the heap
 *
 * A common rule in safety-oriented firmware: dynamic allocation is allowed
 * only while initialising (sizing buffers from a configuration), then the
 * heap is frozen. Nothing is ever freed, so nothing can fragment. Any later
 * allocation attempt is a design error that must be loud.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g init_then_freeze.c -o init_then_freeze && ./init_then_freeze
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static _Alignas(8) uint8_t s_init_heap[2048];
static size_t s_used;
static bool s_frozen;
static unsigned s_violations;

static void *init_alloc(size_t size) {
    if (s_frozen) {
        /* on target: an assert, the fault handler, or an error log entry */
        s_violations++;
        return NULL;
    }
    /* round up to 8 so every block is 8-byte aligned */
    size = (size + 7u) & ~(size_t)7u;
    if (size > sizeof s_init_heap - s_used) {
        return NULL;
    }
    void *p = &s_init_heap[s_used];
    s_used += size;
    return p;
}

static void heap_freeze(void) { s_frozen = true; }

int main(void) {
    printf("--- 1. Allocate while initialising ---\n");
    /* from the configuration, known at boot */
    const unsigned num_sensors = 6;
    int16_t *samples = init_alloc(num_sensors * 32u * sizeof(int16_t));
    if (samples == NULL) {
        return 1;
    }
    printf("sample buffer for %u sensors: %zu of %zu bytes used\n", num_sensors, s_used,
           sizeof s_init_heap);

    printf("\n--- 2. Freeze: later allocations are design errors ---\n");
    heap_freeze();
    printf("init_alloc(16) after the freeze returned %s\n",
           init_alloc(16) == NULL ? "NULL" : "a pointer");
    printf("violations counted: %u  (on target: an assert or an error log entry)\n",
           s_violations);

    printf("\n--- 3. Buffers from initialisation stay valid forever ---\n");
    samples[num_sensors * 32u - 1u] = 42;
    printf("last sample = %d\n", samples[num_sensors * 32u - 1u]);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Allocate while initialising ---
 *   sample buffer for 6 sensors: 384 of 2048 bytes used
 *
 *   --- 2. Freeze: later allocations are design errors ---
 *   init_alloc(16) after the freeze returned NULL
 *   violations counted: 1  (on target: an assert or an error log entry)
 *
 *   --- 3. Buffers from initialisation stay valid forever ---
 *   last sample = 42
 */
