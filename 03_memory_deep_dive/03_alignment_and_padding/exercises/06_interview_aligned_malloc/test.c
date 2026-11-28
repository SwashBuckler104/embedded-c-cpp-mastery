#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(alignment_and_full_usability) {
    for (size_t align = 1; align <= 4096; align <<= 1) {
        for (size_t size = 1; size <= 300; size += 37) {
            uint8_t *p = aligned_malloc(size, align);
            REQUIRE(p != NULL);
            CHECK_EQ((uintptr_t)p % align, 0u);
            memset(p, 0xAB, size); /* ASan: every byte must be inside the allocation */
            CHECK_EQ(p[size - 1], 0xAB);
            aligned_free(p);
        }
    }
}

TEST(many_live_blocks) {
    void *blocks[64];
    for (size_t i = 0; i < 64; i++) {
        blocks[i] = aligned_malloc(i + 1, (size_t)64);
        REQUIRE(blocks[i] != NULL);
        CHECK_EQ((uintptr_t)blocks[i] % 64u, 0u);
    }
    for (size_t i = 0; i < 64; i++) {
        aligned_free(blocks[i]); /* ASan's leak check verifies the raw pointers were freed */
    }
}

TEST(invalid_requests) {
    CHECK(aligned_malloc(16, 0) == NULL);
    CHECK(aligned_malloc(16, 24) == NULL); /* not a power of two */
    CHECK(aligned_malloc(0, 16) == NULL);
    CHECK(aligned_malloc(SIZE_MAX - 4u, 64) == NULL);
    aligned_free(NULL);
}
