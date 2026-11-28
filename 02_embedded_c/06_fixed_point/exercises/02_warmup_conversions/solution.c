#include <math.h>

#include "api.h"

int16_t float_to_q15(float x) {
    if (isnan(x)) {
        return 0;
    }
    float r = roundf(x * 32768.0f);
    if (r >= 32767.0f) {
        return INT16_MAX;
    }
    if (r <= -32768.0f) {
        return INT16_MIN;
    }
    return (int16_t)r;
}

float q15_to_float(int16_t q) { return (float)q / 32768.0f; }

int32_t float_to_q16(float x) {
    if (isnan(x)) {
        return 0;
    }
    float r = roundf(x * 65536.0f);
    /* 2^31 is exactly representable as a float; INT32_MAX is not. */
    if (r >= 2147483648.0f) {
        return INT32_MAX;
    }
    if (r <= -2147483648.0f) {
        return INT32_MIN;
    }
    return (int32_t)r;
}

int32_t q15_to_q16(int16_t q) { return (int32_t)q * 2; }

int16_t q16_to_q15(int32_t q) {
    int64_t r = ((int64_t)q + 1) >> 1; /* drop one fraction bit, ties toward +inf */
    if (r > INT16_MAX) {
        return INT16_MAX;
    }
    if (r < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)r;
}
