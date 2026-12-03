#include <stdio.h>

#include "imu/imu.h"

int main(void) {
    printf("accel_z=%d mg period=%u us\n", (int)imu_read_accel_z_mg(), (unsigned)imu_period_us());
    return 0;
}
