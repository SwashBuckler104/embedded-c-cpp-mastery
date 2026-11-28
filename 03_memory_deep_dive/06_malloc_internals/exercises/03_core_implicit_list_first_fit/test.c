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

TEST(init_validation) {
    CHECK(!mm_init(s_heap + 4, 1024)); /* misaligned */
    CHECK(!mm_init(s_heap, 1020));     /* not a multiple of 8 */
    CHECK(!mm_init(s_heap, 16));       /* too small */
    CHECK(mm_init(s_heap, 1024));
    CHECK_EQ(mm_largest_free(), 1024 - 24); /* pad + prologue + epilogue + hdr/ftr */
}

TEST(alignment_and_no_overlap) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *a = mm_malloc(1);
    uint8_t *b = mm_malloc(13);
    uint8_t *c = mm_malloc(100);
    REQUIRE(a != NULL && b != NULL && c != NULL);
    CHECK_EQ((uintptr_t)a % 8u, 0u);
    CHECK_EQ((uintptr_t)b % 8u, 0u);
    CHECK_EQ((uintptr_t)c % 8u, 0u);
    CHECK(a + 1 <= b && b + 13 <= c); /* first fit from the start: increasing addresses */
    CHECK_EQ(b - a, 16);              /* 1-byte request -> minimum 16-byte block */
}

TEST(free_then_reuse_first_fit) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *a = mm_malloc(40);
    uint8_t *b = mm_malloc(40);
    REQUIRE(a != NULL && b != NULL);
    mm_free(a);
    CHECK_EQ_PTR(mm_malloc(40), a);
    CHECK(mm_malloc(0) == NULL);
    mm_free(NULL);
}

TEST(exhaustion) {
    REQUIRE(mm_init(s_heap, 1024));
    uint8_t *all = mm_malloc(1000);
    REQUIRE(all != NULL);
    memset(all, 0xAB, 1000);
    CHECK(mm_malloc(1) == NULL);
    CHECK(mm_malloc(SIZE_MAX) == NULL);
}

TEST(random_stress) { stress(s_heap, sizeof s_heap, 1u); }
