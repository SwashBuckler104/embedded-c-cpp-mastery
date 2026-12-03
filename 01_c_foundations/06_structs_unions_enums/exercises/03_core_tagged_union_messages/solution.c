/*
 * Solution 03 - Dispatch tagged-union messages into robot state
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef enum { MSG_IMU = 1, MSG_GPS = 2, MSG_BATTERY = 3, MSG_ARM = 4 } msg_type_t;

typedef struct {
    int16_t accel_mg[3];
    int16_t gyro_mdps[3];
} imu_t; /* body frame, forward-right-down */
typedef struct {
    int32_t lat_e7, lon_e7; /* degrees * 1e7, WGS84 */
    int32_t alt_mm;
    uint8_t sats;
} gps_t;
typedef struct {
    uint16_t millivolts;
    int16_t milliamps;
} battery_t;
typedef struct {
    bool arm;
} arm_cmd_t;

typedef struct {
    msg_type_t type;
    union {
        imu_t imu;
        gps_t gps;
        battery_t batt;
        arm_cmd_t arm;
    } u;
} msg_t;

typedef struct {
    imu_t last_imu;
    gps_t last_fix;
    bool has_fix;
    uint16_t battery_mv;
    bool low_battery;
    bool armed;
    uint32_t rejected;
} vehicle_t;

#define MIN_SATS 6u
#define LOW_BATTERY_MV 14000u

/* ===================== SOLUTION ===================== */

msg_t msg_imu(const int16_t accel_mg[3], const int16_t gyro_mdps[3]) {
    msg_t m = {.type = MSG_IMU};
    memcpy(m.u.imu.accel_mg, accel_mg, sizeof m.u.imu.accel_mg);
    memcpy(m.u.imu.gyro_mdps, gyro_mdps, sizeof m.u.imu.gyro_mdps);
    return m;
}

msg_t msg_gps(int32_t lat_e7, int32_t lon_e7, int32_t alt_mm, uint8_t sats) {
    return (msg_t){.type = MSG_GPS, .u.gps = {lat_e7, lon_e7, alt_mm, sats}};
}

msg_t msg_battery(uint16_t millivolts, int16_t milliamps) {
    return (msg_t){.type = MSG_BATTERY, .u.batt = {millivolts, milliamps}};
}

msg_t msg_arm(bool arm) { return (msg_t){.type = MSG_ARM, .u.arm = {arm}}; }

bool vehicle_apply(vehicle_t *v, const msg_t *m) {
    switch (m->type) {
    case MSG_IMU:
        v->last_imu = m->u.imu;
        return true;
    case MSG_GPS:
        if (m->u.gps.sats >= MIN_SATS) {
            v->last_fix = m->u.gps;
            v->has_fix = true;
        } else {
            v->has_fix = false; /* keep the old fix for reference, but it's stale */
        }
        return true;
    case MSG_BATTERY:
        v->battery_mv = m->u.batt.millivolts;
        v->low_battery = m->u.batt.millivolts < LOW_BATTERY_MV;
        return true;
    case MSG_ARM:
        if (m->u.arm.arm && (!v->has_fix || v->low_battery)) {
            v->rejected++;
            return false;
        }
        v->armed = m->u.arm.arm;
        return true;
    default:
        v->rejected++; /* unknown tag: never touch the union */
        return false;
    }
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static vehicle_t fresh(void) { return (vehicle_t){.battery_mv = 16800}; }

static void test_constructors_set_tag_and_payload(void) {
    const int16_t acc[3] = {10, -20, 1000};
    const int16_t gyr[3] = {1, 2, 3};
    msg_t m = msg_imu(acc, gyr);
    check_eq((uintmax_t)m.type, (uintmax_t)MSG_IMU, __LINE__);
    check_eq((uintmax_t)m.u.imu.accel_mg[2], 1000, __LINE__);
    check_eq((uintmax_t)m.u.imu.gyro_mdps[0], 1, __LINE__);
    m = msg_gps(481173000, 115166667, 545400, 9);
    check_eq((uintmax_t)m.type, (uintmax_t)MSG_GPS, __LINE__);
    check_eq((uintmax_t)m.u.gps.lon_e7, 115166667, __LINE__);
    check_eq((uintmax_t)m.u.gps.sats, 9, __LINE__);
    m = msg_battery(15200, -3500);
    check_eq((uintmax_t)m.type, (uintmax_t)MSG_BATTERY, __LINE__);
    check_eq((uintmax_t)m.u.batt.milliamps, (uintmax_t)((int16_t)-3500), __LINE__);
    m = msg_arm(true);
    check_eq((uintmax_t)m.type, (uintmax_t)MSG_ARM, __LINE__);
    check(m.u.arm.arm, __LINE__);
}

static void test_imu_and_battery_update_state(void) {
    vehicle_t v = fresh();
    const int16_t acc[3] = {0, 0, 981};
    const int16_t gyr[3] = {0, 0, 0};
    msg_t m = msg_imu(acc, gyr);
    check(vehicle_apply(&v, &m), __LINE__);
    check_eq((uintmax_t)v.last_imu.accel_mg[2], 981, __LINE__);
    m = msg_battery(13900, 0);
    check(vehicle_apply(&v, &m), __LINE__);
    check_eq((uintmax_t)v.battery_mv, 13900, __LINE__);
    check(v.low_battery, __LINE__);
    m = msg_battery(14000, 0);
    check(vehicle_apply(&v, &m), __LINE__);
    check(!v.low_battery, __LINE__);
}

static void test_gps_fix_needs_six_satellites(void) {
    vehicle_t v = fresh();
    msg_t good = msg_gps(1, 2, 3, 6);
    msg_t weak = msg_gps(9, 9, 9, 5);
    check(vehicle_apply(&v, &good), __LINE__);
    check(v.has_fix, __LINE__);
    check(vehicle_apply(&v, &weak), __LINE__);
    check(!v.has_fix, __LINE__);
    check_eq((uintmax_t)v.last_fix.lat_e7, 1, __LINE__); /* the old fix is kept */
}

static void test_arming_rules(void) {
    vehicle_t v = fresh();
    msg_t arm = msg_arm(true);
    msg_t disarm = msg_arm(false);
    check(!vehicle_apply(&v, &arm), __LINE__); /* no fix yet */
    check(!v.armed, __LINE__);
    check_eq((uintmax_t)v.rejected, 1, __LINE__);
    msg_t fix = msg_gps(1, 2, 3, 10);
    vehicle_apply(&v, &fix);
    msg_t low = msg_battery(13000, 0);
    vehicle_apply(&v, &low);
    check(!vehicle_apply(&v, &arm), __LINE__); /* low battery */
    check_eq((uintmax_t)v.rejected, 2, __LINE__);
    msg_t ok = msg_battery(16000, 0);
    vehicle_apply(&v, &ok);
    check(vehicle_apply(&v, &arm), __LINE__);
    check(v.armed, __LINE__);
    vehicle_apply(&v, &low);
    check(vehicle_apply(&v, &disarm), __LINE__); /* disarm is always allowed */
    check(!v.armed, __LINE__);
}

static void test_unknown_tag_rejected(void) {
    vehicle_t v = fresh();
    msg_t bad = {.type = (msg_type_t)99};
    check(!vehicle_apply(&v, &bad), __LINE__);
    check_eq((uintmax_t)v.rejected, 1, __LINE__);
    bad.type = (msg_type_t)0;
    check(!vehicle_apply(&v, &bad), __LINE__);
    check_eq((uintmax_t)v.rejected, 2, __LINE__);
}

int main(void) {
    run("constructors set tag and payload", test_constructors_set_tag_and_payload);
    run("imu and battery update state", test_imu_and_battery_update_state);
    run("gps fix needs six satellites", test_gps_fix_needs_six_satellites);
    run("arming rules", test_arming_rules);
    run("unknown tag rejected", test_unknown_tag_rejected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
