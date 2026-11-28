#include "api.h"
#include "emb_test.h"

TEST(edge_values) {
    CHECK_EQ(lowest_set_bit(0), 0);
    CHECK_EQ(lowest_set_bit(0x58u), 0x08u);
    CHECK_EQ(lowest_set_bit(0x80000000u), 0x80000000u);
    CHECK_EQ(ctz32(0), -1);
    CHECK_EQ(fls32(0), -1);
    CHECK_EQ(ctz32(1), 0);
    CHECK_EQ(fls32(1), 0);
    CHECK_EQ(fls32(0xFFFFFFFFu), 31);
    CHECK_EQ(ctz32(0x80000000u), 31);
}

TEST(next_pow2_values) {
    CHECK_EQ(next_pow2(0), 1);
    CHECK_EQ(next_pow2(1), 1);
    CHECK_EQ(next_pow2(3), 4);
    CHECK_EQ(next_pow2(64), 64);
    CHECK_EQ(next_pow2(65), 128);
    CHECK_EQ(next_pow2(0x80000000u), 0x80000000u);
    CHECK_EQ(next_pow2(0x80000001u), 0);
}

TEST(sweep_against_builtins) {
    uint32_t x = 1;
    for (int i = 0; i < 200000; i++) {
        x = x * 2654435761u + 7u;
        if (x == 0u) {
            continue;
        }
        if (ctz32(x) != __builtin_ctz(x) || fls32(x) != 31 - __builtin_clz(x)) {
            CHECK_EQ(ctz32(x), __builtin_ctz(x));
            CHECK_EQ(fls32(x), 31 - __builtin_clz(x));
            return;
        }
    }
}
