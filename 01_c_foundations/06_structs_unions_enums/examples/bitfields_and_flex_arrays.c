/*
 * bitfields_and_flex_arrays.c - bit-fields pack small values in RAM, but their
 * layout (bit order, unit size, straddling) is implementation-defined, so they
 * must not describe hardware registers or wire formats. Flexible array members
 * put a variable-length payload at the end of a struct.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "emb_test.h"

typedef struct {
    unsigned armed : 1;
    unsigned mode : 3;      /* 0..7 */
    unsigned fault_code : 4;
    unsigned spare : 8;
} status_bits_t;

TEST(bitfields_pack_flags) {
    status_bits_t s = {.armed = 1, .mode = 5, .fault_code = 9};
    CHECK_EQ(s.mode, 5);
    s.mode = 7;
    CHECK_EQ(s.mode, 7);
    CHECK_EQ(sizeof s, sizeof(unsigned)); /* 16 bits used, one 4-byte unit */
    /* Which bits of the unit hold `armed`? GCC/Clang on little-endian targets:
     * bit 0. On big-endian targets: usually the top bit. The standard leaves
     * it to the implementation, so never overlay this on a register. */
    unsigned raw;
    memcpy(&raw, &s, sizeof raw);
    CHECK_EQ(raw & 1u, 1u); /* true for this host (x86-64/AArch64 Linux) only */
}

TEST(masks_are_the_portable_alternative) {
#define ST_ARMED (1u << 0)
#define ST_MODE_SHIFT 1u
#define ST_MODE_MASK (0x7u << ST_MODE_SHIFT)
    uint32_t reg = 0;
    reg |= ST_ARMED;
    reg = (reg & ~ST_MODE_MASK) | ((5u << ST_MODE_SHIFT) & ST_MODE_MASK);
    CHECK_EQ(reg, 0x0Bu); /* same bits, defined by you, on every compiler */
}

typedef struct {
    uint16_t id;
    uint16_t len;
    uint8_t data[]; /* flexible array member: no storage of its own */
} packet_t;

TEST(flexible_array_member) {
    CHECK_EQ(sizeof(packet_t), 4); /* the flexible array adds nothing */
    const uint8_t payload[] = {1, 2, 3, 4, 5};
    packet_t *p = malloc(offsetof(packet_t, data) + sizeof payload);
    REQUIRE(p != NULL);
    p->id = 7;
    p->len = sizeof payload;
    memcpy(p->data, payload, sizeof payload);
    CHECK_EQ(p->data[4], 5);
    free(p);
}
