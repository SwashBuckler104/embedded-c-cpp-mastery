#include "api.h"
#include "emb_test.h"

TEST(pow2) {
    CHECK(!is_pow2(0));
    CHECK(is_pow2(1));
    CHECK(is_pow2(0x80000000u));
    CHECK(!is_pow2(0xFFFFFFFFu));
    CHECK(!is_pow2(6));
    for (unsigned i = 0; i < 32; i++) {
        CHECK(is_pow2(1u << i));
    }
}

TEST(xor_swap_distinct_and_same) {
    uint32_t a = 0x1234u;
    uint32_t b = 0xABCDu;
    swap_xor(&a, &b);
    CHECK_EQ(a, 0xABCDu);
    CHECK_EQ(b, 0x1234u);
    uint32_t c = 42u;
    swap_xor(&c, &c);
    CHECK_EQ(c, 42u);
}

TEST(sign_extension) {
    CHECK_EQ(sign_extend(0xFFEu, 12), -2);
    CHECK_EQ(sign_extend(0x7FFu, 12), 2047);
    CHECK_EQ(sign_extend(0x800u, 12), -2048);
    CHECK_EQ(sign_extend(0xABCDEFFEu, 12), -2); /* bits above the field ignored */
    CHECK_EQ(sign_extend(1u, 1), -1);
    CHECK_EQ(sign_extend(0u, 1), 0);
    CHECK_EQ(sign_extend(0xFFFFFFFFu, 32), -1);
    CHECK_EQ(sign_extend(0x80000000u, 32), INT32_MIN);
    CHECK_EQ(sign_extend(0x40000000u, 31), -1073741824);
}

TEST(round_up_to_8) {
    CHECK_EQ(round_up8(0), 0);
    CHECK_EQ(round_up8(1), 8);
    CHECK_EQ(round_up8(8), 8);
    CHECK_EQ(round_up8(9), 16);
    CHECK_EQ(round_up8(0xFFFFFFF1u), 0xFFFFFFF8u);
    for (uint32_t x = 0; x < 5000; x++) {
        if (round_up8(x) != ((x + 7u) & ~7u)) {
            CHECK_EQ(round_up8(x), (x + 7u) & ~7u);
            return;
        }
    }
}
