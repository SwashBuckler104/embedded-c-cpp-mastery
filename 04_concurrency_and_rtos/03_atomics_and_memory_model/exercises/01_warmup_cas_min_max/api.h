#ifndef EXTREMES_API_H
#define EXTREMES_API_H
#include <stdatomic.h>
#include <stdint.h>
typedef struct {
    _Atomic int32_t min;
    _Atomic int32_t max;
} extremes_t;
void extremes_init(extremes_t *e);
void extremes_record(extremes_t *e, int32_t v);
#endif
