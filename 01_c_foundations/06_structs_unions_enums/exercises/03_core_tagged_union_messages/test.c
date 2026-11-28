#include "api.h"
#include "emb_test.h"

static vehicle_t fresh(void) { return (vehicle_t){.battery_mv = 16800}; }

TEST(constructors_set_tag_and_payload) {
    const int16_t acc[3] = {10, -20, 1000};
    const int16_t gyr[3] = {1, 2, 3};
    msg_t m = msg_imu(acc, gyr);
    CHECK_EQ(m.type, MSG_IMU);
    CHECK_EQ(m.u.imu.accel_mg[2], 1000);
    CHECK_EQ(m.u.imu.gyro_mdps[0], 1);
    m = msg_gps(481173000, 115166667, 545400, 9);
    CHECK_EQ(m.type, MSG_GPS);
    CHECK_EQ(m.u.gps.lon_e7, 115166667);
    CHECK_EQ(m.u.gps.sats, 9);
    m = msg_battery(15200, -3500);
    CHECK_EQ(m.type, MSG_BATTERY);
    CHECK_EQ(m.u.batt.milliamps, (int16_t)-3500);
    m = msg_arm(true);
    CHECK_EQ(m.type, MSG_ARM);
    CHECK(m.u.arm.arm);
}

TEST(imu_and_battery_update_state) {
    vehicle_t v = fresh();
    const int16_t acc[3] = {0, 0, 981};
    const int16_t gyr[3] = {0, 0, 0};
    msg_t m = msg_imu(acc, gyr);
    CHECK(vehicle_apply(&v, &m));
    CHECK_EQ(v.last_imu.accel_mg[2], 981);
    m = msg_battery(13900, 0);
    CHECK(vehicle_apply(&v, &m));
    CHECK_EQ(v.battery_mv, 13900);
    CHECK(v.low_battery);
    m = msg_battery(14000, 0);
    CHECK(vehicle_apply(&v, &m));
    CHECK(!v.low_battery);
}

TEST(gps_fix_needs_six_satellites) {
    vehicle_t v = fresh();
    msg_t good = msg_gps(1, 2, 3, 6);
    msg_t weak = msg_gps(9, 9, 9, 5);
    CHECK(vehicle_apply(&v, &good));
    CHECK(v.has_fix);
    CHECK(vehicle_apply(&v, &weak));
    CHECK(!v.has_fix);
    CHECK_EQ(v.last_fix.lat_e7, 1); /* the old fix is kept */
}

TEST(arming_rules) {
    vehicle_t v = fresh();
    msg_t arm = msg_arm(true);
    msg_t disarm = msg_arm(false);
    CHECK(!vehicle_apply(&v, &arm)); /* no fix yet */
    CHECK(!v.armed);
    CHECK_EQ(v.rejected, 1);
    msg_t fix = msg_gps(1, 2, 3, 10);
    vehicle_apply(&v, &fix);
    msg_t low = msg_battery(13000, 0);
    vehicle_apply(&v, &low);
    CHECK(!vehicle_apply(&v, &arm)); /* low battery */
    CHECK_EQ(v.rejected, 2);
    msg_t ok = msg_battery(16000, 0);
    vehicle_apply(&v, &ok);
    CHECK(vehicle_apply(&v, &arm));
    CHECK(v.armed);
    vehicle_apply(&v, &low);
    CHECK(vehicle_apply(&v, &disarm)); /* disarm is always allowed */
    CHECK(!v.armed);
}

TEST(unknown_tag_rejected) {
    vehicle_t v = fresh();
    msg_t bad = {.type = (msg_type_t)99};
    CHECK(!vehicle_apply(&v, &bad));
    CHECK_EQ(v.rejected, 1);
    bad.type = (msg_type_t)0;
    CHECK(!vehicle_apply(&v, &bad));
    CHECK_EQ(v.rejected, 2);
}
