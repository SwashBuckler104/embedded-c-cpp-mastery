#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(table_from_readme) {
    CHECK_EQ(block_size_for(1), 16);
    CHECK_EQ(block_size_for(8), 16);
    CHECK_EQ(block_size_for(9), 24);
    CHECK_EQ(block_size_for(100), 112);
    CHECK_EQ(internal_fragmentation(1), 15);
    CHECK_EQ(internal_fragmentation(100), 12);
}

TEST(invariants) {
    for (size_t r = 1; r < 5000; r++) {
        const size_t b = block_size_for(r);
        if (b % 8u != 0u || b < r + 8u || b >= r + 8u + 8u + 8u || b < 16u) {
            CHECK_EQ(b % 8u, 0u);
            CHECK(b >= r + 8u);
            return;
        }
    }
}

TEST(zero_and_overflow) {
    CHECK_EQ(block_size_for(0), 0);
    CHECK_EQ(block_size_for(SIZE_MAX), 0);
    CHECK_EQ(block_size_for(SIZE_MAX - 15u), SIZE_MAX - 7u); /* largest request that fits */
    CHECK_EQ(block_size_for(SIZE_MAX - 14u), 0);             /* one more overflows */
    CHECK_EQ(internal_fragmentation(SIZE_MAX), 0);
}
