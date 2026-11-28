#include "api.h"
#include "emb_test.h"

TEST(div10_edges) {
    CHECK_EQ(div10_u32(0), 0);
    CHECK_EQ(div10_u32(9), 0);
    CHECK_EQ(div10_u32(10), 1);
    CHECK_EQ(div10_u32(99), 9);
    CHECK_EQ(div10_u32(4294967295u), 429496729u);
    CHECK_EQ(div10_u32(4294967290u), 429496729u);
    CHECK_EQ(div10_u32(4294967289u), 429496728u);
}

TEST(div10_and_mod10_sampled_over_the_full_range) {
    uint32_t bad = 0;
    /* Every input near multiples of 10 is where an approximation fails first;
     * step through the whole range with a stride that visits all residues. */
    for (uint64_t x = 0; x <= UINT32_MAX; x += 9973) {
        uint32_t v = (uint32_t)x;
        bad += div10_u32(v) != v / 10u;
        bad += mod10_u32(v) != v % 10u;
        bad += div10_u32(v + 9u > v ? v + 9u : v) != (v + 9u > v ? v + 9u : v) / 10u;
    }
    CHECK_EQ(bad, 0);
}

TEST(div1000_exhaustive) {
    uint32_t bad = 0;
    for (uint32_t x = 0; x <= UINT16_MAX; x++) {
        bad += div1000_u16((uint16_t)x) != x / 1000u;
    }
    CHECK_EQ(bad, 0);
}
