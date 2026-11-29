#include <string.h>

#include "api.h"

imu_sample_t *imu_log_alloc(uint16_t count) {
    const size_t bytes = (size_t)count * sizeof(imu_sample_t); /* no truncation */
    if (count == 0u || bytes > IMU_DMA_MAX_BYTES) {
        return NULL; /* refuse what the DMA can't move */
    }
    imu_sample_t *log = log_alloc(bytes);
    if (log != NULL) {
        memset(log, 0, bytes);
    }
    return log;
}
