/*
 * promotion_and_conversions.c - what C really does with mixed integer types
 *
 * Two rules explain almost every surprise:
 *   1. Integer promotion: any operand smaller than int (char, short, uint8_t,
 *      uint16_t) is converted to int before the operator runs.
 *   2. The usual arithmetic conversions: the two operands are then brought to
 *      a common type. If one is signed and one unsigned of the same size, the
 *      signed one becomes unsigned.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g promotion_and_conversions.c -o promotion_and_conversions && ./promotion_and_conversions
 *
 * Expected warning: -Wsign-compare
 * GCC warns about the comparisons in sections 2 and 3 (Clang only about 3).
 * Each warning points at exactly the bug that section demonstrates.
 */
#include <stdint.h>
#include <stdio.h>

/* _Generic picks a string by the TYPE of x (x itself is not evaluated). */
#define TYPE_NAME(x)                                                                   \
    _Generic((x),                                                                      \
        unsigned char: "unsigned char", signed char: "signed char",                    \
        short: "short", unsigned short: "unsigned short",                              \
        int: "int", unsigned int: "unsigned int",                                      \
        long: "long", unsigned long: "unsigned long",                                  \
        long long: "long long", unsigned long long: "unsigned long long",              \
        default: "other")

int main(void) {
    printf("--- 1. Small types promote to int ---\n");
    uint8_t a = 200;
    uint8_t b = 100;
    printf("a + b has type %s, value %d   (not 300 - 256: no wrap in int)\n",
           TYPE_NAME(a + b), a + b);
    uint8_t sum = (uint8_t)(a + b); /* cut to 8 bits only when stored back */
    printf("(uint8_t)(a + b) = %u   (300 - 256)\n", (unsigned)sum);

    printf("\n--- 2. ~ on a small unsigned value gives a negative int ---\n");
    uint8_t mask = 0x0F;
    printf("~mask has type %s, value %d   (~0x0000000F = 0xFFFFFFF0)\n", TYPE_NAME(~mask),
           ~mask);
    uint8_t expected = 0xF0;
    printf("~mask == 0xF0?           %s   (-16 is not 240: GCC warns here)\n",
           ~mask == expected ? "yes" : "no");
    printf("(uint8_t)~mask == 0xF0?  %s  (cast back to 8 bits first)\n",
           (uint8_t)~mask == expected ? "yes" : "no");

    printf("\n--- 3. Signed meets unsigned of the same size ---\n");
    int neg = -1;
    unsigned int zero = 0u;
    printf("-1 < 0u?        %s   (-1 converts to unsigned: 4294967295)\n",
           neg < zero ? "yes" : "no");
    long wide = -1L; /* long is 64-bit here, so it can hold every unsigned int */
    printf("-1L < 0u?       %s  (0u converts to long instead)\n", wide < zero ? "yes" : "no");
    printf("wide + zero has type %s\n", TYPE_NAME(wide + zero));

    printf("\n--- 4. uint16_t * uint16_t is int arithmetic ---\n");
    uint16_t x = 300;
    uint16_t y = 200;
    printf("x * y = %d   (computed in int: fine here)\n", x * y);
    /* 65535 * 65535 does NOT fit in int: that is undefined behaviour, see
     * demo_ub_u16_multiply.c. Cast one operand to uint32_t first. */
    uint16_t big = 65535;
    printf("(uint32_t)big * big = %u\n", (uint32_t)big * big);

    printf("\n--- 5. Converting to a narrower type ---\n");
    /* To an unsigned type: always defined, the value modulo 2^N. */
    printf("(uint8_t)300  = %u\n", (unsigned)(uint8_t)300);
    printf("(uint16_t)-1  = %u\n", (unsigned)(uint16_t)-1);
    /* To a signed type that can't hold the value: implementation-defined. GCC
     * and Clang wrap modulo 2^N, but portable code must not rely on it. */
    int32_t too_big = 40000;
    printf("(int16_t)40000 = %d   (40000 - 65536, on GCC and Clang)\n", (int)(int16_t)too_big);

    printf("\n--- 6. Integer constants have types too ---\n");
    printf("1          is %s\n", TYPE_NAME(1));
    printf("1u         is %s\n", TYPE_NAME(1u));
    printf("0xFFFFFFFF is %s   (hex: may become unsigned)\n", TYPE_NAME(0xFFFFFFFF));
    printf("4294967295 is %s           (decimal: only signed types)\n", TYPE_NAME(4294967295));
    printf("'a'        is %s            (a character constant is an int in C)\n",
           TYPE_NAME('a'));
    /* 1 << 31 overflows int (undefined); 1u << 31 is fine. Write masks unsigned. */
    printf("1u << 31   = 0x%X\n", 1u << 31);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Small types promote to int ---
 *   a + b has type int, value 300   (not 300 - 256: no wrap in int)
 *   (uint8_t)(a + b) = 44   (300 - 256)
 *
 *   --- 2. ~ on a small unsigned value gives a negative int ---
 *   ~mask has type int, value -16   (~0x0000000F = 0xFFFFFFF0)
 *   ~mask == 0xF0?           no   (-16 is not 240: GCC warns here)
 *   (uint8_t)~mask == 0xF0?  yes  (cast back to 8 bits first)
 *
 *   --- 3. Signed meets unsigned of the same size ---
 *   -1 < 0u?        no   (-1 converts to unsigned: 4294967295)
 *   -1L < 0u?       yes  (0u converts to long instead)
 *   wide + zero has type long
 *
 *   --- 4. uint16_t * uint16_t is int arithmetic ---
 *   x * y = 60000   (computed in int: fine here)
 *   (uint32_t)big * big = 4294836225
 *
 *   --- 5. Converting to a narrower type ---
 *   (uint8_t)300  = 44
 *   (uint16_t)-1  = 65535
 *   (int16_t)40000 = -25536   (40000 - 65536, on GCC and Clang)
 *
 *   --- 6. Integer constants have types too ---
 *   1          is int
 *   1u         is unsigned int
 *   0xFFFFFFFF is unsigned int   (hex: may become unsigned)
 *   4294967295 is long           (decimal: only signed types)
 *   'a'        is int            (a character constant is an int in C)
 *   1u << 31   = 0x80000000
 */
