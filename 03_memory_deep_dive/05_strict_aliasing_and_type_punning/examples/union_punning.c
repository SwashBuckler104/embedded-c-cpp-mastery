/*
 * union_punning.c - reading a different union member reinterprets the bytes (in C)
 *
 * In C (since C99 TC3, kept in C11 and C17), reading a union member other
 * than the one last stored reinterprets the bytes. That is defined, but the
 * value depends on the representation (here IEEE-754 binary32):
 *
 *   bit 31   30 ..... 23   22 .................. 0
 *   [sign]  [exponent, 8]  [mantissa (fraction), 23]
 *
 * In C++ the same code is undefined behaviour (only the active member may be
 * read): use memcpy or std::bit_cast there (see bit_cast.cpp).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g union_punning.c -o union_punning && ./union_punning
 */
#include <stdint.h>
#include <stdio.h>

typedef union {
    float f;
    uint32_t u;
} f32_bits_t;

/* The biased exponent field: the real exponent plus 127. */
static unsigned exponent_field(float x) {
    f32_bits_t v;
    v.f = x;
    return (unsigned)((v.u >> 23) & 0xFFu);
}

int main(void) {
    printf("--- 1. Reading the exponent field of a float ---\n");
    printf("1.0f = 2^0  -> exponent field %u  (0 + 127)\n", exponent_field(1.0f));
    printf("8.0f = 2^3  -> exponent field %u  (3 + 127)\n", exponent_field(8.0f));
    printf("0.5f = 2^-1 -> exponent field %u  (-1 + 127)\n", exponent_field(0.5f));

    printf("\n--- 2. Negative zero has only the sign bit set ---\n");
    f32_bits_t v;
    v.f = -0.0f;
    printf("-0.0f as bits = 0x%08X\n", (unsigned)v.u);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Reading the exponent field of a float ---
 *   1.0f = 2^0  -> exponent field 127  (0 + 127)
 *   8.0f = 2^3  -> exponent field 130  (3 + 127)
 *   0.5f = 2^-1 -> exponent field 126  (-1 + 127)
 *
 *   --- 2. Negative zero has only the sign bit set ---
 *   -0.0f as bits = 0x80000000
 */
