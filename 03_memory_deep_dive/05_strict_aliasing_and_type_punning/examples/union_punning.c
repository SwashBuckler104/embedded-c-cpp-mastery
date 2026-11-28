/*
 * union_punning.c - in C (since C99 TC3, kept in C11/C17), reading a union
 * member other than the one last stored reinterprets the bytes; that's
 * defined, but the value depends on representation. In C++ the same code is
 * undefined behaviour (only the active member may be read): use memcpy or
 * std::bit_cast there (see bit_cast.cpp).
 */
#include <stdint.h>

#include "emb_test.h"

typedef union {
    float f;
    uint32_t u;
} f32_bits_t;

static uint32_t exponent_field(float x) {
    f32_bits_t v;
    v.f = x;
    return (v.u >> 23) & 0xFFu; /* biased exponent of IEEE-754 binary32 */
}

TEST(read_ieee754_fields) {
    CHECK_EQ(exponent_field(1.0f), 127);   /* 2^0, bias 127 */
    CHECK_EQ(exponent_field(8.0f), 130);   /* 2^3 */
    CHECK_EQ(exponent_field(0.5f), 126);
    f32_bits_t v;
    v.f = -0.0f;
    CHECK_EQ(v.u, 0x80000000u);            /* negative zero: sign bit only */
}
