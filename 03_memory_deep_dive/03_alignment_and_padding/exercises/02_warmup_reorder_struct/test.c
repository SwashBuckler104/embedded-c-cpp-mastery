#include "emb_test.h"
#include "gps_status.h"

TEST(minimal_size) { CHECK_EQ(sizeof(gps_status_t), 24); }

TEST(all_fields_still_present) {
    gps_status_t s;
    s.mode = 3;
    s.altitude_m = 1234.5;
    s.satellites = 12;
    s.hdop = 0.9f;
    s.fix_type = 2;
    s.time_of_week_ms = 345600000u;
    s.flags = 0x81;
    s.temp_c10 = -125;
    CHECK_EQ(s.mode, 3);
    CHECK(s.altitude_m == 1234.5);
    CHECK_EQ(s.satellites, 12);
    CHECK(s.hdop == 0.9f);
    CHECK_EQ(s.fix_type, 2);
    CHECK_EQ(s.time_of_week_ms, 345600000u);
    CHECK_EQ(s.flags, 0x81);
    CHECK_EQ(s.temp_c10, -125);
}
