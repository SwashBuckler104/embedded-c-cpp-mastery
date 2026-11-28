#include "api.h"

conv_status_t float_to_i16(float in, int16_t *out) {
    /* TODO: handle NaN, rounding and out-of-range values before converting.
     * This stub just truncates toward zero for in-range values. */
    if (in > -32768.0f && in < 32767.0f) {
        *out = (int16_t)in;
    } else {
        *out = 0;
    }
    return CONV_OK;
}
