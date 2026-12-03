/*
 * sensor.c - the sensor module: a 4-sample moving average
 *
 * static at file scope gives internal linkage: these names are invisible to
 * the linker outside this file, so no other module can touch the filter
 * state or collide with these names. See main.c for how to build.
 */
#include "sensor.h"

#define WINDOW 4u

uint32_t g_sensor_samples_total; /* the one definition (external linkage) */

static int16_t s_window[WINDOW]; /* internal linkage, static storage */
static uint32_t s_count;

static int32_t window_sum(void) { /* helper: internal linkage */
    int32_t sum = 0;
    for (uint32_t i = 0; i < WINDOW; i++) {
        sum += s_window[i];
    }
    return sum;
}

void sensor_init(void) {
    for (uint32_t i = 0; i < WINDOW; i++) {
        s_window[i] = 0;
    }
    s_count = 0;
}

void sensor_push(int16_t raw) {
    s_window[s_count % WINDOW] = raw;
    s_count++;
    g_sensor_samples_total++;
}

int16_t sensor_average(void) {
    const uint32_t n = (s_count < WINDOW) ? s_count : WINDOW;
    if (n == 0u) {
        return 0;
    }
    return (int16_t)(window_sum() / (int32_t)n);
}
