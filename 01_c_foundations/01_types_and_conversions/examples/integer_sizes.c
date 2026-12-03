/*
 * integer_sizes.c - how big is an int? It depends on the platform
 *
 * The C standard only fixes MINIMUM ranges for char, short, int and long.
 * <stdint.h> gives types with exact widths (uint8_t, int32_t, ...), and
 * _Static_assert turns a size assumption into a build error instead of a
 * bug in the field.
 *
 * The output below is for a 64-bit Linux PC (the "LP64" model: long and
 * pointers are 64 bits). On a 32-bit Cortex-M, long and pointers are 4 bytes;
 * int is 4 bytes on both.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g integer_sizes.c -o integer_sizes && ./integer_sizes
 */
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Write down the assumptions this file depends on, checked at compile time.
 * On a platform where they are false, the build stops with this message. */
_Static_assert(CHAR_BIT == 8, "this code assumes 8-bit bytes");
_Static_assert(sizeof(int) == 4, "this code assumes a 32-bit int");

int main(void) {
    printf("--- 1. Basic types: only minimum sizes are guaranteed ---\n");
    printf("char      %zu byte   (always 1, by definition)\n", sizeof(char));
    printf("short     %zu bytes  (at least 2)\n", sizeof(short));
    printf("int       %zu bytes  (at least 2: 4 on PCs and Cortex-M, 2 on AVR)\n", sizeof(int));
    printf("long      %zu bytes  (at least 4: 8 here, 4 on Cortex-M)\n", sizeof(long));
    printf("long long %zu bytes  (at least 8)\n", sizeof(long long));
    printf("void *    %zu bytes  (8 here, 4 on Cortex-M)\n", sizeof(void *));

    printf("\n--- 2. Exact-width types: the same size everywhere ---\n");
    printf("uint8_t  %zu   int16_t %zu   uint32_t %zu   int64_t %zu\n", sizeof(uint8_t),
           sizeof(int16_t), sizeof(uint32_t), sizeof(int64_t));
    printf("UINT16_MAX = %u, INT16_MIN = %d\n", (unsigned)UINT16_MAX, (int)INT16_MIN);
    /* uintptr_t holds a pointer as a number; size_t holds the size of any object. */
    printf("uintptr_t %zu   size_t %zu   (both pointer-sized on Linux and Cortex-M)\n",
           sizeof(uintptr_t), sizeof(size_t));

    printf("\n--- 3. Fast and least types ---\n");
    /* uint_fast8_t: at least 8 bits, whatever the CPU handles fastest. On x86-64
     * glibc it is 1 byte; many 32-bit MCU toolchains pick 4. Good for loop
     * counters when the exact size doesn't matter. uint_least16_t: the smallest
     * type with at least 16 bits. */
    printf("uint_fast8_t %zu   uint_fast16_t %zu   uint_least16_t %zu\n",
           sizeof(uint_fast8_t), sizeof(uint_fast16_t), sizeof(uint_least16_t));

    printf("\n--- 4. Is plain char signed? It depends ---\n");
    /* Plain char is signed on x86 and unsigned on Arm. Never use plain char for
     * numbers: use int8_t or uint8_t, which say what they mean. */
    char c = (char)0xFF;
    int as_int = c;
    printf("(char)0xFF read back as int = %d   (-1 on x86, 255 on Arm)\n", as_int);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Basic types: only minimum sizes are guaranteed ---
 *   char      1 byte   (always 1, by definition)
 *   short     2 bytes  (at least 2)
 *   int       4 bytes  (at least 2: 4 on PCs and Cortex-M, 2 on AVR)
 *   long      8 bytes  (at least 4: 8 here, 4 on Cortex-M)
 *   long long 8 bytes  (at least 8)
 *   void *    8 bytes  (8 here, 4 on Cortex-M)
 *
 *   --- 2. Exact-width types: the same size everywhere ---
 *   uint8_t  1   int16_t 2   uint32_t 4   int64_t 8
 *   UINT16_MAX = 65535, INT16_MIN = -32768
 *   uintptr_t 8   size_t 8   (both pointer-sized on Linux and Cortex-M)
 *
 *   --- 3. Fast and least types ---
 *   uint_fast8_t 1   uint_fast16_t 8   uint_least16_t 2
 *
 *   --- 4. Is plain char signed? It depends ---
 *   (char)0xFF read back as int = -1   (-1 on x86, 255 on Arm)
 */
