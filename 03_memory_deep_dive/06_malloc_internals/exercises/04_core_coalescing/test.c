#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(8) uint8_t s_heap[4096];

/* Random alloc/free with content checks: catches overlapping blocks. */
static void stress(uint8_t *heap, size_t len, unsigned seed_init) {
    REQUIRE(mm_init(heap, len));
    void *live[32] = {0};
    size_t sizes[32] = {0};
    unsigned seed = seed_init;
    for (int step = 0; step < 4000; step++) {
        seed = seed * 1103515245u + 12345u;
        const size_t slot = (seed >> 16) % 32u;
        if (live[slot] != NULL) {
            const uint8_t tag = (uint8_t)slot;
            for (size_t i = 0; i < sizes[slot]; i++) {
                if (((uint8_t *)live[slot])[i] != tag) {
                    CHECK(0 && "block contents were overwritten by another block");
                    return;
                }
            }
            mm_free(live[slot]);
            live[slot] = NULL;
        } else {
            const size_t want = 1u + (seed >> 8) % 200u;
            uint8_t *p = mm_malloc(want);
            if (p != NULL) {
                CHECK_EQ((uintptr_t)p % 8u, 0u);
                CHECK(p >= heap && p + want <= heap + len);
                memset(p, (int)slot, want);
                live[slot] = p;
                sizes[slot] = want;
            }
        }
    }
    for (size_t s = 0; s < 32; s++) {
        mm_free(live[s]);
    }
}

TEST(case2_merge_with_next) {
    REQUIRE(mm_init(s_heap, 1024));
    uint8_t *a = mm_malloc(100);
    uint8_t *b = mm_malloc(100);
    REQUIRE(a && b);
    mm_free(b);           /* b merges with the big free tail */
    mm_free(a);           /* a merges with (b + tail) */
    CHECK_EQ(mm_largest_free(), 1024 - 24);
}

TEST(case3_and_case4) {
    REQUIRE(mm_init(s_heap, 1024));
    uint8_t *a = mm_malloc(100);
    uint8_t *b = mm_malloc(100);
    uint8_t *c = mm_malloc(100);
    uint8_t *guard = mm_malloc(8);
    REQUIRE(a && b && c && guard);
    mm_free(a);
    mm_free(c);
    mm_free(b);           /* case 4: a + b + c become one block */
    uint8_t *big = mm_malloc(320);
    CHECK_EQ_PTR(big, a); /* fits only if all three merged */
}

TEST(fragmentation_needs_coalescing) {
    REQUIRE(mm_init(s_heap, 1024));
    uint8_t *p[8];
    for (int i = 0; i < 8; i++) {
        p[i] = mm_malloc(100);
        REQUIRE(p[i] != NULL);
    }
    for (int i = 0; i < 8; i++) {
        mm_free(p[i]);
    }
    CHECK(mm_malloc(900) != NULL); /* impossible with eight separate 112-byte holes */
}

TEST(random_stress_then_one_block) {
    stress(s_heap, sizeof s_heap, 7u);
    CHECK_EQ(mm_largest_free(), sizeof s_heap - 24); /* everything merged back */
}
