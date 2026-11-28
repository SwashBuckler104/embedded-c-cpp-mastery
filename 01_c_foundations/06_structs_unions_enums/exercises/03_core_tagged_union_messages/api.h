#ifndef TAGGED_MSG_API_H
#define TAGGED_MSG_API_H
#include <stdbool.h>
#include <stdint.h>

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

msg_t msg_imu(const int16_t accel_mg[3], const int16_t gyro_mdps[3]);
msg_t msg_gps(int32_t lat_e7, int32_t lon_e7, int32_t alt_mm, uint8_t sats);
msg_t msg_battery(uint16_t millivolts, int16_t milliamps);
msg_t msg_arm(bool arm);
bool vehicle_apply(vehicle_t *v, const msg_t *m);
#endif
