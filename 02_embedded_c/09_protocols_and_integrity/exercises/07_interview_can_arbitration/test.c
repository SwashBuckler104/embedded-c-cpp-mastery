#include <stdint.h>

#include "api.h"
#include "emb_test.h"

#define STD(id) {(id), false, false}
#define STD_RTR(id) {(id), false, true}
#define EXT(id) {(id), true, false}
#define EXT_RTR(id) {(id), true, true}

TEST(lowest_standard_id_wins) {
    const can_hdr_t f[] = {STD(0x123), STD(0x122), STD(0x7FF)};
    CHECK_EQ(can_arbitration_winner(f, 3), 1);
    CHECK_EQ(can_arbitration_winner(f, 0), -1);
}

TEST(data_beats_remote_with_the_same_id) {
    const can_hdr_t f[] = {STD_RTR(0x100), STD(0x100)};
    CHECK_EQ(can_arbitration_winner(f, 2), 1);
    const can_hdr_t g[] = {EXT_RTR(0x18FF1234), EXT(0x18FF1234)};
    CHECK_EQ(can_arbitration_winner(g, 2), 1);
}

TEST(standard_beats_extended_with_the_same_base) {
    const can_hdr_t f[] = {EXT(0x100u << 18), STD(0x100)};
    CHECK_EQ(can_arbitration_winner(f, 2), 1);
    const can_hdr_t g[] = {EXT((0x100u << 18) | 5u), STD_RTR(0x100)}; /* even a remote frame */
    CHECK_EQ(can_arbitration_winner(g, 2), 1);
    const can_hdr_t h[] = {STD(0x101), EXT(0x100u << 18 | 0x3FFFFu)}; /* lower base wins first */
    CHECK_EQ(can_arbitration_winner(h, 2), 1);
}

TEST(extended_ids_compare_all_29_bits) {
    const can_hdr_t f[] = {EXT(0x18FF1234), EXT(0x18FF1200), EXT(0x18FF1201)};
    CHECK_EQ(can_arbitration_winner(f, 3), 1);
    const can_hdr_t g[] = {EXT(0x0CF00400), EXT(0x18FEF100), STD(0x700)};
    CHECK_EQ(can_arbitration_winner(g, 3), 0); /* base 0x33C beats 0x700 */
}

TEST(filters) {
    uint32_t filter = 0, mask = 0;
    const uint32_t group[] = {0x120, 0x121, 0x122, 0x123};
    REQUIRE(can_filter_for(group, 4, 11, &filter, &mask));
    CHECK_EQ(mask, 0x7FCu);
    CHECK_EQ(filter, 0x120u);
    CHECK_EQ(can_filter_count(mask, 11), 4u); /* exact */

    const uint32_t apart[] = {0x100, 0x200};
    REQUIRE(can_filter_for(apart, 2, 11, &filter, &mask));
    CHECK_EQ(mask, 0x4FFu);
    CHECK_EQ(filter, 0x000u);
    CHECK_EQ(can_filter_count(mask, 11), 4u); /* 0x000, 0x100, 0x200, 0x300: two extra */

    const uint32_t one[] = {0x18FF1234};
    REQUIRE(can_filter_for(one, 1, 29, &filter, &mask));
    CHECK_EQ(mask, 0x1FFFFFFFu);
    CHECK_EQ(filter, 0x18FF1234u);
    CHECK_EQ(can_filter_count(mask, 29), 1u);
    CHECK_EQ(can_filter_count(0, 11), 2048u);
    CHECK(!can_filter_for(one, 0, 11, &filter, &mask));
}
