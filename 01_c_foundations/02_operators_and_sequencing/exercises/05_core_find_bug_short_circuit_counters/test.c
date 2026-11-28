#include <string.h>

#include "api.h"
#include "emb_test.h"

static can_frame_t make(uint16_t id, uint8_t dlc) {
    can_frame_t f;
    memset(&f, 0, sizeof f);
    f.id = id;
    f.dlc = dlc;
    for (uint8_t i = 0; i < 8; i++) {
        f.data[i] = (uint8_t)(i * 17u + 3u);
    }
    f.crc = frame_crc(&f);
    return f;
}

TEST(good_frame_passes) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x123, 8);
    CHECK(rx_validate(&f, &s));
    CHECK_EQ(s.frames, 1);
    CHECK_EQ(s.bad_id + s.bad_dlc + s.bad_crc, 0);
}

TEST(each_single_failure_counted) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x123, 4);
    f.crc ^= 0xFF;
    CHECK(!rx_validate(&f, &s));
    CHECK_EQ(s.bad_crc, 1);
}

TEST(all_failures_of_one_frame_counted) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x123, 4);
    f.id = 0x900;   /* bad id */
    f.dlc = 12;     /* bad dlc */
    f.crc = (uint8_t)(frame_crc(&f) ^ 0x5A); /* bad crc */
    CHECK(!rx_validate(&f, &s));
    CHECK_EQ(s.frames, 1);
    CHECK_EQ(s.bad_id, 1);
    CHECK_EQ(s.bad_dlc, 1);
    CHECK_EQ(s.bad_crc, 1);
}

TEST(bad_id_with_bad_crc) {
    rx_stats_t s = {0};
    can_frame_t f = make(0x7FF, 2);
    f.id = 0xFFFF;
    CHECK(!rx_validate(&f, &s)); /* crc was computed for the old id */
    CHECK_EQ(s.bad_id, 1);
    CHECK_EQ(s.bad_dlc, 0);
    CHECK_EQ(s.bad_crc, 1);
}
