#include "api.h"

typedef union {
    float f;
    uint32_t u;
} f32_view_t;

static uint32_t raw_bits(float f) {
    f32_view_t v;
    v.f = f;
    return v.u; /* defined in C: reinterprets the object representation */
}

f32_parts_t f32_decompose(float f) {
    const uint32_t u = raw_bits(f);
    const uint32_t e = (u >> 23) & 0xFFu;
    f32_parts_t p;
    p.sign = (unsigned)(u >> 31);
    p.mantissa = u & 0x7FFFFFu;
    if (e == 0u) {
        p.exponent = -126;
    } else if (e == 0xFFu) {
        p.exponent = 128;
    } else {
        p.exponent = (int)e - 127;
    }
    return p;
}

f32_class_t f32_classify(float f) {
    const uint32_t u = raw_bits(f);
    const uint32_t e = (u >> 23) & 0xFFu;
    const uint32_t m = u & 0x7FFFFFu;
    if (e == 0u) {
        return (m == 0u) ? F32_ZERO : F32_SUBNORMAL;
    }
    if (e == 0xFFu) {
        return (m == 0u) ? F32_INFINITE : F32_NAN;
    }
    return F32_NORMAL;
}
