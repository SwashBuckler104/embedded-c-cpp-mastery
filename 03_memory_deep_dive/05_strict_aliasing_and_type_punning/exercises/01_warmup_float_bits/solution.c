#include <string.h>

#include "api.h"

_Static_assert(sizeof(float) == sizeof(uint32_t), "binary32 float expected");
_Static_assert(sizeof(double) == sizeof(uint64_t), "binary64 double expected");

uint32_t f32_to_bits(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    return u;
}

float bits_to_f32(uint32_t u) {
    float f;
    memcpy(&f, &u, sizeof f);
    return f;
}

uint64_t f64_to_bits(double d) {
    uint64_t u;
    memcpy(&u, &d, sizeof u);
    return u;
}

float f32_negate_bits(float f) { return bits_to_f32(f32_to_bits(f) ^ 0x80000000u); }
