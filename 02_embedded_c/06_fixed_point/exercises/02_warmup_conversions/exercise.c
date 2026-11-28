#include "api.h"

/* TODO: these truncate and never saturate */
int16_t float_to_q15(float x) {
    (void)x;
    return 0;
}
float q15_to_float(int16_t q) { return (float)q / 32768.0f; }
int32_t float_to_q16(float x) {
    (void)x;
    return 0;
}
int32_t q15_to_q16(int16_t q) { return q; }
int16_t q16_to_q15(int32_t q) { return (int16_t)(q >> 16); }
