#ifndef TRUNCATED_SIZE_API_H
#define TRUNCATED_SIZE_API_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t t_us;
    int16_t accel[3], gyro[3];
    uint16_t flags;
} imu_sample_t;

#define IMU_DMA_MAX_BYTES 65535u

imu_sample_t *imu_log_alloc(uint16_t count);

void *log_alloc(size_t n);
void log_free(void *p);
#endif
