/*
 * glibc_malloc_probe.c - what a general-purpose malloc really does with
 * your request, measured on glibc (x86-64 Linux):
 *   - every chunk carries a size header (8 bytes on 64-bit)
 *   - chunks are 16-byte aligned with a 32-byte minimum (24 usable bytes)
 *   - malloc_usable_size() reports the rounded-up usable size
 * The numbers are glibc-specific; the lesson is that a request of n bytes
 * always costs more than n, and how much more depends on the allocator.
 */
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "emb_test.h"

TEST(usable_size_rounds_up) {
    const size_t requests[] = {1, 8, 24, 25, 100, 1000};
    for (size_t i = 0; i < sizeof requests / sizeof requests[0]; i++) {
        void *p = malloc(requests[i]);
        REQUIRE(p != NULL);
        const size_t usable = malloc_usable_size(p);
        printf("malloc(%4zu) -> usable %4zu, address %% 16 = %lu\n", requests[i], usable,
               (unsigned long)((uintptr_t)p % 16u));
        CHECK(usable >= requests[i]);
        CHECK_EQ((uintptr_t)p % 16u, 0u); /* glibc: 2 * sizeof(size_t) alignment */
        free(p);
    }
}
