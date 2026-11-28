#include "api.h"

int32_t q16_mul(int32_t a, int32_t b) {
    /* TODO: overflows in 32 bits and truncates */
    return (int32_t)((uint32_t)a * (uint32_t)b >> 16);
}

int32_t q16_div(int32_t a, int32_t b) {
    /* TODO */
    (void)b;
    return a;
}
