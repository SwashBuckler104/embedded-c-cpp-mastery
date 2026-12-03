/*
 * Exercise 03 - core (25-30 min) - Dispatch tagged-union messages into robot state
 *
 * A flight controller's message bus carries one msg_t per sensor update: a tag plus a union of
 * payloads. Write the constructors and the dispatcher that folds messages into the vehicle
 * state.
 *
 *     typedef enum { MSG_IMU = 1, MSG_GPS = 2, MSG_BATTERY = 3, MSG_ARM = 4 } msg_type_t;
 *
 *     // body frame, FRD (forward-right-down)
 *     typedef struct { int16_t accel_mg[3]; int16_t gyro_mdps[3]; } imu_t;
 *     // WGS84
 *     typedef struct { int32_t lat_e7, lon_e7; int32_t alt_mm; uint8_t sats; } gps_t;
 *     typedef struct { uint16_t millivolts; int16_t milliamps; } battery_t;
 *     typedef struct { bool arm; } arm_cmd_t;
 *
 *     typedef struct {
 *         msg_type_t type;
 *         union { imu_t imu; gps_t gps; battery_t batt; arm_cmd_t arm; } u;
 *     } msg_t;
 *
 *     typedef struct {
 *         imu_t last_imu;
 *         gps_t last_fix;     bool has_fix;      // valid fix: sats >= 6
 *         uint16_t battery_mv; bool low_battery; // low: below 14000 mV
 *         bool armed;
 *         uint32_t rejected;  // messages refused (unknown type, or an illegal command)
 *     } vehicle_t;
 *
 *     msg_t msg_imu(const int16_t accel_mg[3], const int16_t gyro_mdps[3]);
 *     msg_t msg_gps(int32_t lat_e7, int32_t lon_e7, int32_t alt_mm, uint8_t sats);
 *     msg_t msg_battery(uint16_t millivolts, int16_t milliamps);
 *     msg_t msg_arm(bool arm);
 *
 *     bool vehicle_apply(vehicle_t *v, const msg_t *m);  // false if the message was rejected
 *
 * Rules for vehicle_apply:
 *
 * - MSG_IMU: store it.
 * - MSG_GPS: store the fix and set has_fix only if sats >= 6. Otherwise keep the previous fix,
 *   clear has_fix, and still return true (the message was valid).
 * - MSG_BATTERY: store the voltage and update low_battery.
 * - MSG_ARM: arming is refused (reject, return false) if there's no GPS fix or the battery is
 *   low. Disarming is always accepted.
 * - Any other tag: count it in rejected and return false. Only ever read the union member that
 *   matches the tag.
 *
 * Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

msg_t msg_imu(const int16_t accel_mg[3], const int16_t gyro_mdps[3]) {
    /* TODO */
    (void)accel_mg;
    (void)gyro_mdps;
    return (msg_t){0};
}

msg_t msg_gps(int32_t lat_e7, int32_t lon_e7, int32_t alt_mm, uint8_t sats) {
    /* TODO */
    (void)lat_e7;
    (void)lon_e7;
    (void)alt_mm;
    (void)sats;
    return (msg_t){0};
}

msg_t msg_battery(uint16_t millivolts, int16_t milliamps) {
    /* TODO */
    (void)millivolts;
    (void)milliamps;
    return (msg_t){0};
}

msg_t msg_arm(bool arm) {
    /* TODO */
    (void)arm;
    return (msg_t){0};
}

bool vehicle_apply(vehicle_t *v, const msg_t *m) {
    /* TODO */
    (void)v;
    (void)m;
    return false;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Constructors can return a compound literal: return (msg_t){.type = MSG_BATTERY, .u.batt =
 *    {millivolts, milliamps}};. Arrays inside a struct can't be assigned directly, so copy them
 *    element by element or with memcpy.
 *
 * 2. A switch (m->type) with a default: for unknown tags. Every rejected message increments
 *    rejected, including a refused arm command.
 *
 * 3. Assigning a whole member struct is fine: v->last_imu = m->u.imu;.
 */
