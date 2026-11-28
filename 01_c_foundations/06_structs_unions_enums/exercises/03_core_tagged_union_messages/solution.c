#include <string.h>

#include "api.h"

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
