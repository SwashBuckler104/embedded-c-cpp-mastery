#ifndef MAVG_API_H
#define MAVG_API_H
#include <stdint.h>
#define MAVG_WINDOW 8
typedef struct {
    int16_t samples[MAVG_WINDOW];
    uint8_t next;
    uint8_t count;
    int32_t sum;
} mavg_t;
void mavg_init(mavg_t *m);
int16_t mavg_push(mavg_t *m, int16_t x);
#endif
