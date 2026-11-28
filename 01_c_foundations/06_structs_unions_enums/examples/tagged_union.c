/*
 * tagged_union.c - a union holds one of several members in the same storage;
 * a tag says which one is valid. This is how C code represents "one of these
 * message types" without the heap.
 *
 *   msg_t:  +------+-----+----------------------------------+
 *           | type | pad | union: imu (12) / gps (16) / batt  |
 *           +------+-----+----------------------------------+
 *            sizeof(msg_t) = 4 (tag+pad) + 16 (largest member) = 20
 */
#include <stdint.h>

#include "emb_test.h"

typedef enum { MSG_IMU, MSG_GPS, MSG_BATTERY } msg_type_t;

typedef struct {
    int16_t accel_mg[3];
    int16_t gyro_mdps[3];
} imu_t;
typedef struct {
    int32_t lat_e7, lon_e7; /* degrees * 1e7 */
    int32_t alt_mm;
    uint32_t time_ms;
} gps_t;
typedef struct {
    uint16_t millivolts;
    int16_t milliamps;
} battery_t;

typedef struct {
    msg_type_t type;
    union {
        imu_t imu;
        gps_t gps;
        battery_t batt;
    } u;
} msg_t;

static int32_t describe(const msg_t *m) {
    switch (m->type) { /* -Wswitch warns if a msg_type_t value has no case */
    case MSG_IMU:
        return m->u.imu.accel_mg[2];
    case MSG_GPS:
        return m->u.gps.alt_mm;
    case MSG_BATTERY:
        return m->u.batt.millivolts;
    }
    return -1; /* a corrupted tag: still handle it */
}

TEST(union_size_is_the_largest_member_plus_tag) {
    CHECK_EQ(sizeof(imu_t), 12);
    CHECK_EQ(sizeof(gps_t), 16);
    CHECK_EQ(sizeof(((msg_t *)0)->u), 16);
    CHECK_EQ(sizeof(msg_t), 20);
}

TEST(dispatch_on_the_tag) {
    msg_t a = {.type = MSG_IMU, .u.imu = {.accel_mg = {0, 0, 1000}}};
    msg_t b = {.type = MSG_GPS, .u.gps = {.alt_mm = 545400}};
    msg_t c = {.type = MSG_BATTERY, .u.batt = {.millivolts = 16800}};
    CHECK_EQ(describe(&a), 1000);
    CHECK_EQ(describe(&b), 545400);
    CHECK_EQ(describe(&c), 16800);
}
