#include "api.h"
#include "emb_test.h"

static uint32_t ref32(uint32_t x) {
    uint32_t r = 0;
    for (unsigned i = 0; i < 32; i++) {
        if (x & (1u << i)) {
            r |= 1u << (31u - i);
        }
    }
    return r;
}

TEST(known_values) {
    CHECK_EQ(reverse8_table(0x01), 0x80);
    CHECK_EQ(reverse8_table(0xB4), 0x2D);
    CHECK_EQ(reverse32_loop(1u), 0x80000000u);
    CHECK_EQ(reverse32_swap(0x00000001u), 0x80000000u);
    CHECK_EQ(reverse32_swap(0x12345678u), 0x1E6A2C48u);
    CHECK_EQ(reverse32_loop(0xFFFF0000u), 0x0000FFFFu);
}

TEST(all_bytes) {
    for (unsigned b = 0; b < 256; b++) {
        CHECK_EQ(reverse8_table((uint8_t)b), ref32(b) >> 24);
    }
}

TEST(random_words) {
    uint32_t x = 0x9E3779B9u;
    for (int i = 0; i < 50000; i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        if (reverse32_loop(x) != ref32(x) || reverse32_swap(x) != ref32(x)) {
            CHECK_EQ(reverse32_loop(x), ref32(x));
            CHECK_EQ(reverse32_swap(x), ref32(x));
            return;
        }
    }
}
