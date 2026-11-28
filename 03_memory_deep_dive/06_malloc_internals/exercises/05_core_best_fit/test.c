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

TEST(best_fit_preserves_the_large_hole) {
    REQUIRE(mm_init(s_heap, 1024));
    uint8_t *big_hole = mm_malloc(56);   /* 64-byte block */
    uint8_t *guard1 = mm_malloc(8);
    uint8_t *small_hole = mm_malloc(24); /* 32-byte block */
    uint8_t *guard2 = mm_malloc(8);
    REQUIRE(big_hole && guard1 && small_hole && guard2);
    uint8_t *rest = mm_malloc(mm_largest_free()); /* fill everything else */
    REQUIRE(rest != NULL);
    mm_free(big_hole);
    mm_free(small_hole);
    /* First fit would split the 64-byte hole for this 24-byte request ... */
    CHECK_EQ_PTR(mm_malloc(24), small_hole);
    /* ... and then this one would fail. Best fit keeps the 64-byte hole. */
    CHECK_EQ_PTR(mm_malloc(56), big_hole);
}

TEST(exact_fit_preferred) {
    REQUIRE(mm_init(s_heap, 1024));
    uint8_t *a = mm_malloc(100);
    uint8_t *g = mm_malloc(8);
    uint8_t *b = mm_malloc(40);
    uint8_t *g2 = mm_malloc(8);
    REQUIRE(a && g && b && g2);
    mm_free(a);
    mm_free(b);
    CHECK_EQ_PTR(mm_malloc(40), b);
}

TEST(random_stress) { stress(s_heap, sizeof s_heap, 3u); }
