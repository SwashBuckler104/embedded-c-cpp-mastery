#include "api.h"
#include "emb_test.h"

static uint32_t lcg(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

TEST(known_values) {
    CHECK_EQ(popcount_loop(0), 0);
    CHECK_EQ(popcount_swar(0), 0);
    CHECK_EQ(popcount_loop(0xFFFFFFFFu), 32);
    CHECK_EQ(popcount_swar(0xFFFFFFFFu), 32);
    CHECK_EQ(popcount_swar(0x80000001u), 2);
    CHECK_EQ(parity32(0), 0);
    CHECK_EQ(parity32(0x80000000u), 1);
    CHECK_EQ(parity32(0x3u), 0);
    CHECK_EQ(hamming_distance(0xF0u, 0x0Fu), 8);
}

TEST(random_against_builtins) {
    uint32_t s = 12345u;
    for (int i = 0; i < 100000; i++) {
        const uint32_t x = lcg(&s);
        const unsigned want = (unsigned)__builtin_popcount(x);
        if (popcount_loop(x) != want || popcount_swar(x) != want ||
            parity32(x) != (unsigned)__builtin_parity(x)) {
            CHECK_EQ(popcount_loop(x), want);
            CHECK_EQ(popcount_swar(x), want);
            CHECK_EQ(parity32(x), (unsigned)__builtin_parity(x));
            return;
        }
    }
}
