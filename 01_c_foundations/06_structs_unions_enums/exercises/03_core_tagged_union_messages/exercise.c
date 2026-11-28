#include "api.h"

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
