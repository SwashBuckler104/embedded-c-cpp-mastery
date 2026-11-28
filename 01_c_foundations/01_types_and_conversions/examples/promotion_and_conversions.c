/*
 * promotion_and_conversions.c - every arithmetic operand narrower than int is
 * first promoted to int, then the "usual arithmetic conversions" bring both
 * operands to a common type. Mixing signed and unsigned of the same rank
 * converts the signed one to unsigned.
 */
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

#define TYPE_NAME(x)                                                                    \
    _Generic((x), unsigned char: "unsigned char", signed char: "signed char",           \
             short: "short", unsigned short: "unsigned short", int: "int",              \
             unsigned int: "unsigned int", long: "long", unsigned long: "unsigned long", \
             long long: "long long", unsigned long long: "unsigned long long",          \
             default: "other")

TEST(small_types_promote_to_int) {
    uint8_t a = 200;
    uint8_t b = 100;
    /* a + b is computed in int: 300, not 300 mod 256. */
    printf("type of a + b: %s, value %d\n", TYPE_NAME(a + b), a + b);
    CHECK_STR(TYPE_NAME(a + b), "int");
    CHECK_EQ(a + b, 300);
    /* Truncation only happens when the int result is stored back. */
    uint8_t sum = (uint8_t)(a + b);
    CHECK_EQ(sum, 44); /* 300 - 256 */
}

TEST(complement_of_small_unsigned_is_negative) {
    uint8_t mask = 0x0F;
    /* ~mask promotes first: ~0x0000000F == 0xFFFFFFF0 == -16 as int. */
    CHECK_STR(TYPE_NAME(~mask), "int");
    CHECK_EQ((intmax_t)~mask, (intmax_t)-16);
    /* Comparing it with a uint8_t value therefore surprises people: */
    uint8_t expected = 0xF0;
    /* GCC spots this exact trap: "comparison of promoted bitwise complement of
     * an unsigned value with unsigned" (-Wsign-compare). Silenced only to show
     * what the expression evaluates to. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
    CHECK(~mask != expected); /* -16 != 240 */
#pragma GCC diagnostic pop
    CHECK((uint8_t)~mask == expected); /* cast back first */
}

TEST(signed_meets_unsigned) {
    int neg = -1;
    unsigned int zero = 0u;
    /* Same rank: int converts to unsigned int. -1 becomes UINT_MAX. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wsign-conversion"
    int less = neg < zero; /* the comparison the compiler warns about */
#pragma GCC diagnostic pop
    CHECK_EQ(less, 0);
    /* With a wider signed type (long is 64-bit on LP64), unsigned int fits,
     * so the unsigned operand converts to long instead and the maths is sane. */
    long wide = -1L;
    CHECK(wide < (long)zero);
    CHECK_STR(TYPE_NAME(wide + zero), "long");
}

TEST(u16_times_u16_is_int_arithmetic) {
    uint16_t a = 300;
    uint16_t b = 200;
    /* Both promote to int: fine here, but 65535 * 65535 overflows int (UB):
     * see demo_ub_u16_multiply.c. Cast one operand to uint32_t first. */
    uint32_t product = (uint32_t)a * b;
    CHECK_EQ(product, 60000);
    uint16_t big = 65535;
    CHECK_EQ((uint32_t)big * big, 4294836225u);
}

TEST(conversion_to_narrower_types) {
    /* Unsigned target: always well defined, value mod 2^N. */
    CHECK_EQ((uint8_t)300, 44);
    CHECK_EQ((uint16_t)-1, 65535);
    /* Signed target, value out of range: implementation-defined (GCC and
     * Clang wrap modulo 2^N). Don't rely on it in portable code. */
    int32_t big = 40000;
    int16_t narrowed = (int16_t)big;
    CHECK_EQ((intmax_t)narrowed, (intmax_t)(40000 - 65536));
}

TEST(integer_constants_have_types_too) {
    CHECK_STR(TYPE_NAME(1), "int");
    CHECK_STR(TYPE_NAME(1u), "unsigned int");
    CHECK_STR(TYPE_NAME(0xFFFFFFFF), "unsigned int"); /* hex: next type that fits */
    CHECK_STR(TYPE_NAME(4294967295), "long");         /* decimal: signed types only */
    CHECK_STR(TYPE_NAME('a'), "int");                 /* char constants are int in C */
    /* 1 << 31 overflows int (UB); 1u << 31 is fine. Write register masks unsigned. */
    CHECK_EQ(1u << 31, 0x80000000u);
}
