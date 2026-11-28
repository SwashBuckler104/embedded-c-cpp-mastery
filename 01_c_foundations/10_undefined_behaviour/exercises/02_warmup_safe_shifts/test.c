#include "api.h"
#include "emb_test.h"

TEST(bit_all_positions) {
    for (unsigned n = 0; n < 32; n++) {
        CHECK_EQ(bit_u32(n), (uint64_t)1 << n);
    }
    CHECK_EQ(bit_u32(32), 0);
    CHECK_EQ(bit_u32(1000), 0);
}

TEST(shifts_large_counts) {
    CHECK_EQ(shl_u32(0x80000001u, 1), 0x00000002u);
    CHECK_EQ(shl_u32(1u, 31), 0x80000000u);
    CHECK_EQ(shl_u32(1u, 32), 0);
    CHECK_EQ(shr_u32(0x80000000u, 31), 1);
    CHECK_EQ(shr_u32(0xFFFFFFFFu, 32), 0);
    CHECK_EQ(shr_u32(0xFFFFFFFFu, 0), 0xFFFFFFFFu);
}

TEST(mask_widths) {
    CHECK_EQ(mask_lo(0), 0);
    CHECK_EQ(mask_lo(1), 1);
    CHECK_EQ(mask_lo(12), 0xFFF);
    CHECK_EQ(mask_lo(31), 0x7FFFFFFFu);
    CHECK_EQ(mask_lo(32), 0xFFFFFFFFu);
}
