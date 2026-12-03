/*
 * q_formats.c - fixed point: a real number stored as an integer count of a fixed fraction
 *
 * value = raw / 2^f. "Qm.f" has m integer bits (plus the sign, for signed
 * formats) and f fraction bits.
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
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g q_formats.c -o q_formats && ./q_formats
 */
#include <stdint.h>
#include <stdio.h>

#define Q16_ONE 65536

int main(void) {
    printf("--- 1. Representation: raw integer, implied fraction ---\n");
    int16_t half_q15 = 16384;    /* 0.5 * 2^15 */
    int32_t pi_q16 = 205887;     /* round(3.14159265 * 65536) */
    int16_t minus_two_q8 = -512; /* -2.0 * 2^8 */
    printf("Q15    raw %6d = %f\n", half_q15, half_q15 / 32768.0);
    printf("Q16.16 raw %6d = %f   (pi, to the nearest 1/65536)\n", (int)pi_q16, pi_q16 / 65536.0);
    printf("Q8.8   raw %6d = %f\n", minus_two_q8, minus_two_q8 / 256.0);

    printf("\n--- 2. Adding is free; multiplying needs a shift ---\n");
    int32_t a = (int32_t)(1.5 * Q16_ONE);  /* 98304 */
    int32_t b = (int32_t)(2.25 * Q16_ONE); /* 147456 */
    printf("1.5 + 2.25 = raw %d = %f   (same format: just add)\n", (int)(a + b),
           (a + b) / 65536.0);
    /* a * b has 32 fraction bits and needs 64 bits of storage: widen, multiply, shift back. */
    int32_t product = (int32_t)(((int64_t)a * b) >> 16);
    printf("1.5 * 2.25 = raw %d = %f\n", (int)product, product / 65536.0);

    printf("\n--- 3. The step size is the same everywhere ---\n");
    /* Unlike float, the resolution doesn't shrink for big values. */
    int32_t tiny = 1; /* 1/65536 */
    int32_t big = 30000 * Q16_ONE;
    printf("(30000 + 1/65536) - 30000 = raw %d   (exact; a float at 30000 has steps of ~0.002)\n",
           (int)((big + tiny) - big));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Representation: raw integer, implied fraction ---
 *   Q15    raw  16384 = 0.500000
 *   Q16.16 raw 205887 = 3.141586   (pi, to the nearest 1/65536)
 *   Q8.8   raw   -512 = -2.000000
 *
 *   --- 2. Adding is free; multiplying needs a shift ---
 *   1.5 + 2.25 = raw 245760 = 3.750000   (same format: just add)
 *   1.5 * 2.25 = raw 221184 = 3.375000
 *
 *   --- 3. The step size is the same everywhere ---
 *   (30000 + 1/65536) - 30000 = raw 1   (exact; a float at 30000 has steps of ~0.002)
 */
