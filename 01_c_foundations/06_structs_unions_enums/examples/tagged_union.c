/*
 * tagged_union.c - one of several message types in the same storage, with a tag
 *
 * A union holds one of its members at a time, all in the same bytes. A tag
 * next to it says which member is valid. This is how C code stores "one of
 * these message types" without the heap.
 *
 *   msg_t:  +------+---------------------------------------------+
 *           | type | union: imu (12) / gps (16) / batt (4) bytes  |
 *           +------+---------------------------------------------+
 *            sizeof(msg_t) = 4 (tag) + 16 (the largest member) = 20
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g tagged_union.c -o tagged_union && ./tagged_union
 */
#include <stdint.h>
#include <stdio.h>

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

/* Read only the member the tag says is valid. */
static int32_t main_value(const msg_t *m) {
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

int main(void) {
    printf("--- 1. A union is as big as its largest member ---\n");
    msg_t probe;
    printf("imu_t %zu, gps_t %zu, battery_t %zu bytes\n", sizeof(imu_t), sizeof(gps_t),
           sizeof(battery_t));
    printf("the union %zu bytes, msg_t %zu bytes (tag + union)\n", sizeof probe.u, sizeof probe);

    printf("\n--- 2. Switch on the tag ---\n");
    msg_t a = {.type = MSG_IMU, .u.imu = {.accel_mg = {0, 0, 1000}}};
    msg_t b = {.type = MSG_GPS, .u.gps = {.alt_mm = 545400}};
    msg_t c = {.type = MSG_BATTERY, .u.batt = {.millivolts = 16800}};
    printf("IMU message:     accel z = %d mg\n", (int)main_value(&a));
    printf("GPS message:     altitude = %d mm\n", (int)main_value(&b));
    printf("battery message: %d mV\n", (int)main_value(&c));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A union is as big as its largest member ---
 *   imu_t 12, gps_t 16, battery_t 4 bytes
 *   the union 16 bytes, msg_t 20 bytes (tag + union)
 *
 *   --- 2. Switch on the tag ---
 *   IMU message:     accel z = 1000 mg
 *   GPS message:     altitude = 545400 mm
 *   battery message: 16800 mV
 */
