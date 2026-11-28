/* sensor.h - the PUBLIC interface of the sensor module. Only declarations:
 * no storage is defined in a header (each .c that includes it would get a
 * copy, or the link would fail with duplicate definitions). */
#ifndef SENSOR_H
#define SENSOR_H
#include <stdint.h>

void sensor_init(void);
void sensor_push(int16_t raw);
int16_t sensor_average(void);

/* A shared global, declared here and DEFINED in exactly one .c file. */
extern uint32_t g_sensor_samples_total;
#endif
