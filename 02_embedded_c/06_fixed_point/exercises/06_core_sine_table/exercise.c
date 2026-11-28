#include "api.h"

int16_t sin_q15(uint16_t angle) {
    /* TODO: first quadrant only, no interpolation */
    return kSinQuarter[(angle >> 8) & 63u];
}

int16_t cos_q15(uint16_t angle) {
    /* TODO */
    (void)angle;
    return 0;
}
