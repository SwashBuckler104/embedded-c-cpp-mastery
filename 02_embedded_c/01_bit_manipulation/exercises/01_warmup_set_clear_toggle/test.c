#include "api.h"
#include "emb_test.h"

TEST(set_each_bit) {
    for (unsigned n = 0; n < 32; n++) {
        CHECK_EQ(bit_set(0u, n), (uint32_t)1u << n);
        CHECK_EQ(bit_set(0xFFFFFFFFu, n), 0xFFFFFFFFu);
    }
}

TEST(clear_each_bit) {
    for (unsigned n = 0; n < 32; n++) {
        CHECK_EQ(bit_clear(0xFFFFFFFFu, n), ~((uint32_t)1u << n));
        CHECK_EQ(bit_clear(0u, n), 0u);
    }
}

TEST(toggle_twice_is_identity) {
    const uint32_t v = 0xA5A5F00Fu;
    for (unsigned n = 0; n < 32; n++) {
        CHECK(bit_toggle(v, n) != v);
        CHECK_EQ(bit_toggle(bit_toggle(v, n), n), v);
    }
}

TEST(test_returns_bool) {
    CHECK(bit_test(0x80000000u, 31) == true);
    CHECK(bit_test(0x80000000u, 30) == false);
    CHECK(bit_test(0x00000100u, 8) == true);
}
