/*
 * arena_per_frame.c - a bump arena for per-cycle scratch memory: no free, only reset
 *
 * Allocation is "align the offset, add the size". There is no per-object
 * free, only a reset of the whole arena:
 *
 *   s_scratch: [gains 64][tile 300][pad][acc 64][ ....... free ....... ]
 *              ^ base                           ^ base + used
 *
 * Perfect for per-cycle scratch memory: a control loop or an image pipeline
 * allocates temporaries during one frame and resets the arena at the start
 * of the next. O(1), zero fragmentation, no headers.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g arena_per_frame.c -o arena_per_frame && ./arena_per_frame
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t *base;
    size_t cap;
    size_t used;
} arena_t;

static void *arena_alloc(arena_t *a, size_t size, size_t align) {
    const uintptr_t cur = (uintptr_t)(a->base + a->used);
    const size_t pad = (size_t)((0u - cur) & (align - 1u));
    if (pad > a->cap - a->used || size > a->cap - a->used - pad) {
        return NULL;
    }
    void *p = a->base + a->used + pad;
    a->used += pad + size;
    return p;
}

static _Alignas(16) uint8_t s_scratch[1024];

int main(void) {
    arena_t frame = {s_scratch, sizeof s_scratch, 0};
    for (int cycle = 0; cycle < 2; cycle++) {
        printf("--- %d. Cycle %d: allocate the temporaries ---\n", cycle + 1, cycle);
        /* "free" everything from the previous cycle at once */
        frame.used = 0;
        float *gains = arena_alloc(&frame, 16 * sizeof(float), _Alignof(float));
        uint8_t *tile = arena_alloc(&frame, 300, 1);
        double *acc = arena_alloc(&frame, 8 * sizeof(double), _Alignof(double));
        if (gains == NULL || tile == NULL || acc == NULL) {
            return 1;
        }
        printf("gains at offset %3td  (64 bytes)\n", (uint8_t *)gains - s_scratch);
        printf("tile  at offset %3td  (300 bytes, alignment 1)\n", tile - s_scratch);
        printf("acc   at offset %3td  (364 rounded up to a multiple of 8)\n",
               (uint8_t *)acc - s_scratch);
        printf("used: %zu of %zu bytes\n\n", frame.used, frame.cap);
    }
    printf("--- 3. Running out is a NULL, never a crash ---\n");
    printf("arena_alloc(4096) returned %s\n",
           arena_alloc(&frame, 4096, 1) == NULL ? "NULL" : "a pointer");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Cycle 0: allocate the temporaries ---
 *   gains at offset   0  (64 bytes)
 *   tile  at offset  64  (300 bytes, alignment 1)
 *   acc   at offset 368  (364 rounded up to a multiple of 8)
 *   used: 432 of 1024 bytes
 *
 *   --- 2. Cycle 1: allocate the temporaries ---
 *   gains at offset   0  (64 bytes)
 *   tile  at offset  64  (300 bytes, alignment 1)
 *   acc   at offset 368  (364 rounded up to a multiple of 8)
 *   used: 432 of 1024 bytes
 *
 *   --- 3. Running out is a NULL, never a crash ---
 *   arena_alloc(4096) returned NULL
 */
