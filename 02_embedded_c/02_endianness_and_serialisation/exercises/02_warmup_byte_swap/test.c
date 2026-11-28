#include "api.h"
#include "emb_test.h"

TEST(known_values) {
    CHECK_EQ(bswap16(0xABCDu), 0xCDABu);
    CHECK_EQ(bswap32(0x11223344u), 0x44332211u);
    CHECK_EQ(bswap64(0x0102030405060708ull), 0x0807060504030201ull);
    CHECK_EQ(bswap16(0x00FFu), 0xFF00u);
}

TEST(random_against_builtins) {
    uint64_t s = 0x9E3779B97F4A7C15ull;
    for (int i = 0; i < 20000; i++) {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        const uint32_t w = (uint32_t)s;
        const uint16_t h = (uint16_t)s;
        if (bswap64(s) != __builtin_bswap64(s) || bswap32(w) != __builtin_bswap32(w) ||
            bswap16(h) != __builtin_bswap16(h)) {
            CHECK_EQ(bswap64(s), __builtin_bswap64(s));
            CHECK_EQ(bswap32(w), __builtin_bswap32(w));
            CHECK_EQ(bswap16(h), __builtin_bswap16(h));
            return;
        }
    }
}
