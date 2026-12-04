/*
 * aliasing_rules.c - which pointer types may access an object (the "effective type" rule)
 *
 * C17 6.5p7: an object may be accessed only through an lvalue of
 *   - its own type (or a qualified version: const, volatile)
 *   - the signed or unsigned variant of its type
 *   - an aggregate or union that contains such a member
 *   - a character type (char, signed char, unsigned char)
 * Everything else is undefined, and the optimiser assumes it never happens.
 * To reinterpret bytes as another type, copy them with memcpy.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g aliasing_rules.c -o aliasing_rules && ./aliasing_rules
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int32_t x;
    int32_t y;
} point_t;

int main(void) {
    printf("--- 1. Accesses the rule allows ---\n");
    int32_t i = -1;
    /* the unsigned variant of the same type: allowed */
    const uint32_t *u = (const uint32_t *)&i;
    printf("int32_t -1 read as uint32_t:  0x%08X\n", (unsigned)*u);
    /* a character type may read any object */
    const unsigned char *bytes = (const unsigned char *)&i;
    printf("its first byte via unsigned char: 0x%02X\n", (unsigned)bytes[0]);
    /* a pointer to a struct, converted, points to its first member */
    point_t p = {3, 4};
    const int32_t *first = (const int32_t *)(const void *)&p;
    printf("first member of {3, 4}: %d\n", (int)*first);

    printf("\n--- 2. memcpy is the portable way to pun ---\n");
    const float f = 1.0f;
    uint32_t bits;
    /* copies the object representation; at -O2 this is one register move */
    memcpy(&bits, &f, sizeof bits);
    printf("bits of 1.0f = 0x%08X  (sign 0, exponent 127, mantissa 0)\n", (unsigned)bits);

    printf("\n--- 3. A character type may write any object too ---\n");
    uint32_t w = 0;
    unsigned char *b = (unsigned char *)&w;
    b[0] = 0x78;
    b[1] = 0x56;
    b[2] = 0x34;
    b[3] = 0x12;
    printf("bytes 78 56 34 12 -> w = 0x%08X  (little-endian: byte 0 is the low byte)\n",
           (unsigned)w);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Accesses the rule allows ---
 *   int32_t -1 read as uint32_t:  0xFFFFFFFF
 *   its first byte via unsigned char: 0xFF
 *   first member of {3, 4}: 3
 *
 *   --- 2. memcpy is the portable way to pun ---
 *   bits of 1.0f = 0x3F800000  (sign 0, exponent 127, mantissa 0)
 *
 *   --- 3. A character type may write any object too ---
 *   bytes 78 56 34 12 -> w = 0x12345678  (little-endian: byte 0 is the low byte)
 */
