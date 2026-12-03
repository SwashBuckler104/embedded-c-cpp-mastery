#ifndef IMU_IMU_H
#define IMU_IMU_H
#include <stdint.h>

#ifndef IMU_RATE_HZ
#error "IMU_RATE_HZ must be defined by the imu library's build settings"
#endif

/* Sample period in microseconds, computed from the build-time rate. */
static inline uint32_t imu_period_us(void) { return 1000000u / IMU_RATE_HZ; }

int32_t imu_read_accel_z_mg(void);
#endif
