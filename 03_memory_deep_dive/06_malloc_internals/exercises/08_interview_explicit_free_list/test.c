#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(8) uint8_t s_heap[8192];

TEST(list_tracks_every_free_block) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    CHECK_EQ(mm_free_list_length(), 1);
    void *live[48] = {0};
    unsigned seed = 11u;
    for (int step = 0; step < 6000; step++) {
        seed = seed * 1103515245u + 12345u;
        const size_t slot = (seed >> 16) % 48u;
        if (live[slot] != NULL) {
            mm_free(live[slot]);
            live[slot] = NULL;
        } else {
            live[slot] = mm_malloc(1u + (seed >> 8) % 150u);
            if (live[slot] != NULL) {
                memset(live[slot], (int)slot, 1);
            }
        }
        if (mm_free_list_length() != mm_free_block_count()) {
            CHECK_EQ(mm_free_list_length(), mm_free_block_count());
            return;
        }
    }
    for (size_t s = 0; s < 48; s++) {
        mm_free(live[s]);
    }
    CHECK_EQ(mm_free_list_length(), 1);
    CHECK_EQ(mm_largest_free(), sizeof s_heap - 24);
}

TEST(lifo_reuse_of_most_recently_freed) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *a = mm_malloc(64);
    uint8_t *g1 = mm_malloc(8);
    uint8_t *b = mm_malloc(64);
    uint8_t *g2 = mm_malloc(8);
    REQUIRE(a && g1 && b && g2);
    mm_free(a);
    mm_free(b);                     /* b is now at the front of the list */
    CHECK_EQ_PTR(mm_malloc(64), b); /* an address-ordered heap walk would return a */
    CHECK_EQ_PTR(mm_malloc(64), a);
}

TEST(minimum_block_holds_two_pointers) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *a = mm_malloc(1);
    uint8_t *b = mm_malloc(1);
    REQUIRE(a && b);
    CHECK_EQ(b - a, 24); /* 4 + 16 (two pointers) + 4 */
}
