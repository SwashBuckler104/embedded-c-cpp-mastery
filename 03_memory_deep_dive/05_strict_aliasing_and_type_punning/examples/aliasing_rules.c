/*
 * aliasing_rules.c - the "effective type" rule (C17 6.5p7) in practice.
 * An object may be accessed only through an lvalue of:
 *   - its own type (or a qualified version: const/volatile)
 *   - the signed/unsigned variant of its type
 *   - an aggregate or union containing such a member
 *   - a character type (char, signed char, unsigned char)
 * Everything else is undefined, and the optimiser assumes it never happens.
 */
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

typedef struct {
    int32_t x;
    int32_t y;
} point_t;

TEST(allowed_accesses) {
    int32_t i = -1;
    const uint32_t *u = (const uint32_t *)&i;   /* signed/unsigned variant: OK */
    CHECK_EQ(*u, 0xFFFFFFFFu);

    const unsigned char *bytes = (const unsigned char *)&i; /* char view: always OK */
    CHECK_EQ(bytes[0], 0xFF);

    point_t p = {3, 4};
    const int32_t *first = (const int32_t *)(const void *)&p; /* pointer to first member: OK */
    CHECK_EQ(*first, 3);
}

TEST(memcpy_is_the_portable_pun) {
    const float f = 1.0f;
    uint32_t bits;
    memcpy(&bits, &f, sizeof bits); /* copies the object representation */
    CHECK_EQ(bits, 0x3F800000u);
    /* At -O2 this compiles to a single register move (movd on x86-64, vmov on ARM). */
}

TEST(char_may_write_any_object_too) {
    uint32_t w = 0;
    unsigned char *b = (unsigned char *)&w;
    b[0] = 0x78;
    b[1] = 0x56;
    b[2] = 0x34;
    b[3] = 0x12;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    CHECK_EQ(w, 0x12345678u);
#endif
}
