#include "api.h"
#include "emb_test.h"

TEST(down_and_up) {
    CHECK_EQ(align_down(100, 32), 96);
    CHECK_EQ(align_up(100, 32), 128);
    CHECK_EQ(align_up(128, 32), 128);
    CHECK_EQ(align_down(128, 32), 128);
    CHECK_EQ(align_up(0, 4096), 0);
    CHECK_EQ(align_up(1, 4096), 4096);
    CHECK_EQ(align_up(13, 1), 13);
}

TEST(is_aligned_and_padding) {
    CHECK(is_aligned(0x20000000u, 8));
    CHECK(!is_aligned(0x20000004u, 8));
    CHECK(is_aligned(7, 1));
    CHECK_EQ(align_padding(100, 32), 28);
    CHECK_EQ(align_padding(96, 32), 0);
    CHECK_EQ(align_padding(1, 2), 1);
}

TEST(overflow_detected) {
    CHECK_EQ(align_up(UINTPTR_MAX - 2u, 16), 0);
    CHECK_EQ(align_up(UINTPTR_MAX - 15u, 16), UINTPTR_MAX - 15u); /* already aligned */
    CHECK_EQ(align_down(UINTPTR_MAX, 16), UINTPTR_MAX - 15u);
}

TEST(sweep_against_division) {
    for (uintptr_t a = 1; a <= 256; a <<= 1) {
        for (uintptr_t x = 0; x < 1000; x++) {
            const uintptr_t down = (x / a) * a;
            const uintptr_t up = ((x + a - 1) / a) * a;
            if (align_down(x, a) != down || align_up(x, a) != up ||
                align_padding(x, a) != up - x || is_aligned(x, a) != (x % a == 0)) {
                CHECK_EQ(align_down(x, a), down);
                CHECK_EQ(align_up(x, a), up);
                return;
            }
        }
    }
}
