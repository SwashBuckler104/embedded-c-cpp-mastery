/*
 * arena_per_frame.c - a bump (linear) arena: allocation is "align the
 * offset, add the size"; there is no per-object free, only a reset of the
 * whole arena. Perfect for per-cycle scratch memory: a control loop or an
 * image-processing pipeline allocates temporaries during one frame and
 * resets the arena at the start of the next. O(1), zero fragmentation, no
 * headers.
 */
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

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

TEST(per_frame_scratch) {
    arena_t frame = {s_scratch, sizeof s_scratch, 0};
    for (int cycle = 0; cycle < 3; cycle++) {
        frame.used = 0; /* "free" everything from the previous cycle at once */
        float *gains = arena_alloc(&frame, 16 * sizeof(float), _Alignof(float));
        uint8_t *tile = arena_alloc(&frame, 300, 1);
        double *acc = arena_alloc(&frame, 8 * sizeof(double), _Alignof(double));
        REQUIRE(gains && tile && acc);
        CHECK_EQ((uintptr_t)acc % _Alignof(double), 0u);
        CHECK(frame.used <= sizeof s_scratch);
    }
    CHECK(arena_alloc(&frame, 4096, 1) == NULL); /* exhaustion is a NULL, never a crash */
}
