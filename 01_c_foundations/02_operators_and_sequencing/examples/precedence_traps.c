/*
 * precedence_traps.c - the operator precedence mistakes that show up in
 * driver code, what the compiler says about each, and the parenthesised form
 * you meant. With -Wall -Werror most of them never compile; the ones that
 * get through are the reason to parenthesise anything non-obvious.
 */
#include <stdint.h>

#include "emb_test.h"

#define STATUS_READY 0x01u
#define FLAG_CRC 0x80u

TEST(comparison_binds_tighter_than_bitwise_and) {
    uint32_t status = 0x02u; /* READY bit clear */
    /* Meant: (status & STATUS_READY) == 0. Written without parentheses it is
     * status & (STATUS_READY == 0) == status & 0 == 0, always "not ready".
     * GCC: "suggest parentheses around comparison in operand of '&'". */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
    uint32_t wrong = status & STATUS_READY == 0;
#pragma GCC diagnostic pop
    CHECK_EQ(wrong, 0);                              /* claims "ready"...   */
    CHECK_EQ((status & STATUS_READY) == 0, 1);       /* ...but it is not    */
}

TEST(shift_binds_looser_than_addition) {
    uint32_t hi = 0x12, lo = 0x34;
    /* Meant: (hi << 8) + lo. Written as hi << 8 + lo it shifts by 8 + 0x34.
     * Both compilers warn (-Wparentheses / -Wshift-op-parentheses). Use | for
     * combining fields: it states intent and has no carries. */
    CHECK_EQ((hi << 8) | lo, 0x1234);
}

TEST(ternary_binds_looser_than_everything_but_assignment) {
    uint8_t flags = FLAG_CRC;
    uint32_t payload = 10;
    /* Meant: 4 + payload + (has CRC ? 2 : 0). Without the parentheses the
     * whole sum becomes the condition. Neither GCC nor Clang warns when the
     * condition is a mask like this (exercise 04). */
    uint32_t wrong = 4u + payload + (flags & FLAG_CRC) ? 2u : 0u;
    uint32_t right = 4u + payload + ((flags & FLAG_CRC) ? 2u : 0u);
    CHECK_EQ(wrong, 2);
    CHECK_EQ(right, 16);
}

TEST(postfix_increment_binds_tighter_than_dereference) {
    uint8_t buf[3] = {10, 20, 30};
    uint8_t *p = buf;
    uint8_t first = *p++;   /* *(p++): read buf[0], then advance p */
    CHECK_EQ(first, 10);
    CHECK_EQ_PTR(p, buf + 1);
    (*p)++;                 /* increment the byte p points at */
    CHECK_EQ(buf[1], 21);
    uint8_t now = ++*p;     /* ++(*p): increment the byte, then read it */
    CHECK_EQ(now, 22);
}

TEST(logical_not_binds_tighter_than_everything) {
    uint32_t reg = 0x4u;
    /* !reg & 0x4 is (!reg) & 0x4 == 0 & 0x4 == 0. Both compilers warn. */
    CHECK_EQ(!(reg & 0x4u), 0);
    CHECK_EQ(!!reg, 1); /* !! normalises any non-zero value to 1 */
}

TEST(assignment_is_right_associative_and_has_a_value) {
    int a, b, c;
    a = b = c = 7;       /* a = (b = (c = 7)) */
    CHECK(a == 7 && b == 7 && c == 7);
    /* if (x = 0) assigns and tests the result; GCC/Clang warn unless the
     * assignment is wrapped in an extra pair of parentheses. */
}
