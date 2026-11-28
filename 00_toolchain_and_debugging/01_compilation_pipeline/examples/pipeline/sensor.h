/* sensor.h - the interface: declarations only, safe to include anywhere. */
#ifndef PIPELINE_SENSOR_H
#define PIPELINE_SENSOR_H
#include <stdint.h>

#define SENSOR_SCALE 4 /* a macro: gone after preprocessing */

int32_t sensor_read_mg(void); /* defined in sensor.c */
extern uint32_t g_reads;      /* defined in sensor.c */

#endif
