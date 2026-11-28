#include "api.h"

uint16_t sat_add_u16(uint16_t a, uint16_t b) {
    /* TODO: clamp to UINT16_MAX instead of wrapping */
    return (uint16_t)(a + b);
}

int16_t sat_add_i16(int16_t a, int16_t b) {
    /* TODO: clamp to [INT16_MIN, INT16_MAX] */
    return (int16_t)(a + b);
}

int32_t sat_add_i32(int32_t a, int32_t b) {
    /* TODO: clamp without ever overflowing (and without int64_t) */
    (void)b;
    return a;
}
