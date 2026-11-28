#ifndef GPS_STATUS_H
#define GPS_STATUS_H
#include <stdint.h>

/* Largest alignment first: 8 + 4 + 4 + 2 + 2 + 1 + 1 + 1 = 23 bytes of data,
 * rounded up to the struct alignment (8) = 24. */
typedef struct {
    double altitude_m;
    float hdop;
    uint32_t time_of_week_ms;
    uint16_t satellites;
    int16_t temp_c10;
    uint8_t mode;
    uint8_t fix_type;
    uint8_t flags;
} gps_status_t;

#endif
