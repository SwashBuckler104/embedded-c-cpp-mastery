#ifndef GPS_STATUS_H
#define GPS_STATUS_H
#include <stdint.h>

/* TODO: reorder the members to minimise sizeof (currently 40 on x86-64). */
typedef struct {
    uint8_t mode;
    double altitude_m;
    uint16_t satellites;
    float hdop;
    uint8_t fix_type;
    uint32_t time_of_week_ms;
    uint8_t flags;
    int16_t temp_c10;
} gps_status_t;

#endif
