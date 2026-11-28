/*
 * q_formats.c - fixed point stores a real number as an integer count of a
 * fixed fraction: value = raw / 2^f. "Qm.f" has m integer bits (plus sign for
 * signed formats) and f fraction bits.
 *
 *   format   storage   range                      resolution
 *   Q15      int16_t   [-1, 1 - 2^-15]            3.05e-5
 *   Q31      int32_t   [-1, 1 - 2^-31]            4.66e-10
 *   Q8.8     int16_t   [-128, 128 - 2^-8]         0.0039
 *   Q16.16   int32_t   [-32768, 32768 - 2^-16]    1.53e-5
 *
 * Addition and subtraction are plain integer operations (same format both
 * sides). Multiplication doubles the fraction bits, so the product must be
 * shifted back, from a wider intermediate.
 */
#include <stdint.h>

#include "emb_test.h"

#define Q16_ONE 65536

TEST(representation) {
    int16_t half_q15 = 16384;          /* 0.5 * 2^15 */
    int32_t pi_q16 = 205887;           /* round(3.14159265 * 65536) */
    int16_t minus_two_q8 = -512;       /* -2.0 * 2^8 */
    CHECK(half_q15 / 32768.0 == 0.5);
    CHECK(pi_q16 / 65536.0 > 3.14158 && pi_q16 / 65536.0 < 3.14160); /* 3.141586 */
    CHECK(minus_two_q8 / 256.0 == -2.0);
}

TEST(add_is_free_multiply_needs_a_shift) {
    int32_t a = (int32_t)(1.5 * Q16_ONE);  /* 98304 */
    int32_t b = (int32_t)(2.25 * Q16_ONE); /* 147456 */
    CHECK_EQ(a + b, (int32_t)(3.75 * Q16_ONE));
    /* a * b has 32 fraction bits and needs 64 bits of storage. */
    int64_t wide = (int64_t)a * b;
    int32_t product = (int32_t)(wide >> 16);
    CHECK_EQ(product, (int32_t)(3.375 * Q16_ONE));
}

TEST(resolution_is_fixed_not_relative) {
    /* Unlike float, the step size is the same everywhere in the range. */
    int32_t tiny = 1; /* 1/65536 */
    int32_t big = 30000 * Q16_ONE;
    CHECK_EQ((big + tiny) - big, tiny); /* exact; a float at 30000 has a step of ~0.002 */
}
