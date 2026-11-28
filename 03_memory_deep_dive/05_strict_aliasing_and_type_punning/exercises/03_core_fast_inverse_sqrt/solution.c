#include <stdint.h>
#include <string.h>

#include "api.h"

static uint32_t bits_of(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    return u;
}

static float float_of(uint32_t u) {
    float f;
    memcpy(&f, &u, sizeof f);
    return f;
}

float fast_rsqrt(float x, int iterations) {
    float y = float_of(0x5F3759DFu - (bits_of(x) >> 1));
    for (int k = 0; k < iterations; k++) {
        y = y * (1.5f - 0.5f * x * y * y);
    }
    return y;
}
