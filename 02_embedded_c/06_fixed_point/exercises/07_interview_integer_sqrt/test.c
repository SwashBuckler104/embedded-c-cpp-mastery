#include "api.h"
#include "emb_test.h"

static int exact32(uint32_t x, uint32_t r) {
    return (uint64_t)r * r <= x && ((uint64_t)r + 1) * (r + 1) > x;
}

TEST(isqrt32_small_and_special) {
    CHECK_EQ(isqrt32(0), 0);
    CHECK_EQ(isqrt32(1), 1);
    CHECK_EQ(isqrt32(3), 1);
    CHECK_EQ(isqrt32(4), 2);
    CHECK_EQ(isqrt32(99), 9);
    CHECK_EQ(isqrt32(100), 10);
    CHECK_EQ(isqrt32(0xFFFFFFFFu), 65535);
    CHECK_EQ(isqrt32(65535u * 65535u), 65535);
    CHECK_EQ(isqrt32(65535u * 65535u - 1u), 65534);
}

TEST(isqrt32_exact_everywhere_sampled) {
    unsigned bad = 0;
    for (uint64_t x = 0; x <= 0xFFFFFFFFull; x += 65521u) {
        bad += !exact32((uint32_t)x, isqrt32((uint32_t)x));
    }
    for (uint32_t r = 0; r < 65536u; r += 7u) { /* around perfect squares */
        uint32_t sq = r * r;
        bad += !exact32(sq, isqrt32(sq));
        if (sq > 0) {
            bad += !exact32(sq - 1u, isqrt32(sq - 1u));
        }
    }
    CHECK_EQ(bad, 0);
}

TEST(isqrt64) {
    CHECK_EQ(isqrt64(0), 0);
    CHECK_EQ(isqrt64(1ull << 62), 1u << 31);
    CHECK_EQ(isqrt64(0xFFFFFFFFFFFFFFFFull), 0xFFFFFFFFu);
    CHECK_EQ(isqrt64(1000000000000ull), 1000000u);
    CHECK_EQ(isqrt64(999999999999ull), 999999u);
}

TEST(sqrt_q16) {
    CHECK_EQ(sqrt_q16(4u << 16), 2u << 16);   /* sqrt(4) = 2 */
    CHECK_EQ(sqrt_q16(1u << 16), 1u << 16);
    CHECK_EQ(sqrt_q16(1u << 14), 1u << 15);   /* sqrt(0.25) = 0.5 */
    CHECK_EQ(sqrt_q16(2u << 16), 92681u);     /* 1.41421 * 65536 = 92681.9 */
    CHECK_EQ(sqrt_q16(0xFFFFFFFFu), 16777215u); /* sqrt(65536 - 2^-16) * 65536, floored */
}
