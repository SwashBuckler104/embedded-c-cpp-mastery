#include <string.h>

#include "api.h"

imu_sample_t *imu_log_alloc(uint16_t count) {
    const uint16_t bytes = (uint16_t)(count * sizeof(imu_sample_t)); /* DMA length is 16 bits */
    if (count == 0u) {
        return NULL;
    }
    imu_sample_t *log = log_alloc(bytes);
    if (log != NULL) {
        memset(log, 0, count * sizeof(imu_sample_t));
    }
    return log;
}
