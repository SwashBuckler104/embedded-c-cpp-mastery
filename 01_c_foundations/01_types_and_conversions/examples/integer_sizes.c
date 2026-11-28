/*
 * integer_sizes.c - the C standard only fixes minimum ranges for the basic
 * integer types. <stdint.h> gives exact widths, and _Static_assert turns a
 * size assumption into a build error instead of a field bug.
 *
 * Host values assume LP64 (x86-64/AArch64 Linux). On a Cortex-M (ILP32)
 * long and pointers are 4 bytes; int is 4 bytes on both.
 */
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

/* Document the assumptions this code depends on, at compile time. */
_Static_assert(CHAR_BIT == 8, "this code assumes 8-bit bytes");
_Static_assert(sizeof(int) == 4, "this code assumes a 32-bit int");

TEST(basic_type_sizes) {
    printf("char %zu, short %zu, int %zu, long %zu, long long %zu, void* %zu\n",
           sizeof(char), sizeof(short), sizeof(int), sizeof(long), sizeof(long long),
           sizeof(void *));
    /* Guaranteed by the standard on every platform: */
    CHECK_EQ(sizeof(char), 1);
    CHECK(sizeof(short) >= 2);
    CHECK(sizeof(long) >= 4);
    CHECK(sizeof(long long) >= 8);
    CHECK(sizeof(short) <= sizeof(int) && sizeof(int) <= sizeof(long));
}

TEST(exact_width_types) {
    /* intN_t/uintN_t: exactly N bits, two's complement, no padding. */
    CHECK_EQ(sizeof(uint8_t), 1);
    CHECK_EQ(sizeof(int16_t), 2);
    CHECK_EQ(sizeof(uint32_t), 4);
    CHECK_EQ(sizeof(int64_t), 8);
    CHECK_EQ(UINT16_MAX, 65535);
    CHECK_EQ((intmax_t)INT16_MIN, (intmax_t)-32768);
    /* Pointer-sized integers for address arithmetic, size_t for object sizes. */
    CHECK_EQ(sizeof(uintptr_t), sizeof(void *));
    CHECK_EQ(sizeof(size_t), sizeof(void *)); /* true on Linux and Cortex-M, not everywhere */
}

TEST(fast_and_least_types) {
    /* uint_fast8_t: at least 8 bits, whatever is fastest. On x86-64 glibc it is
     * 1 byte; on many 32-bit MCUs toolchains pick 4. Good for loop counters
     * when you don't care about the exact size. */
    printf("uint_fast8_t %zu, uint_fast16_t %zu, uint_least16_t %zu\n", sizeof(uint_fast8_t),
           sizeof(uint_fast16_t), sizeof(uint_least16_t));
    CHECK(sizeof(uint_fast16_t) >= 2);
    CHECK_EQ(sizeof(uint_least16_t), 2);
}

TEST(char_signedness_is_implementation_defined) {
    /* Plain char is signed on x86 and unsigned on ARM (AAPCS). Never use plain
     * char for numbers: use int8_t/uint8_t. */
    char c = (char)0xFF;
    int as_int = c;
    printf("plain char 0xFF reads back as %d on this target\n", as_int);
    CHECK(as_int == -1 || as_int == 255);
}
