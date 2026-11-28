#include <math.h>

#include "api.h"

conv_status_t float_to_i16(float in, int16_t *out) {
    if (isnan(in)) {
        *out = 0;
        return CONV_NAN;
    }
    float r = roundf(in); /* halves away from zero; infinities stay infinite */
    if (r > (float)INT16_MAX) {
        *out = INT16_MAX;
        return CONV_CLAMPED;
    }
    if (r < (float)INT16_MIN) {
        *out = INT16_MIN;
        return CONV_CLAMPED;
    }
    *out = (int16_t)r; /* in range, so the conversion is defined */
    return CONV_OK;
}
