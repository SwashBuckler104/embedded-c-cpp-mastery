/*
 * unaligned_access.c - reading multi-byte values from arbitrary byte
 * offsets. The only portable way in C is memcpy (or byte-wise assembly).
 * GCC and Clang turn a fixed-size memcpy into a single load wherever the
 * target allows unaligned loads (x86, Cortex-M3/M4/M7 for LDR/LDRH), and into
 * byte loads where it doesn't (Cortex-M0, many DSPs).
 */
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

static uint32_t load_u32_native(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, sizeof v); /* defined at any alignment, no aliasing issue */
    return v;
}

/* GCC/Clang packed attribute: members at any offset, the compiler emits
 * whatever access sequence is safe for the target. Fine for describing wire
 * layouts in a header, but taking &rec.value and passing it on as a plain
 * uint32_t* loses that knowledge (GCC warns: -Waddress-of-packed-member). */
typedef struct __attribute__((packed)) {
    uint8_t id;
    uint32_t value;
    uint16_t crc;
} packed_rec_t;

_Static_assert(sizeof(packed_rec_t) == 7, "no padding when packed");

TEST(memcpy_load_at_every_offset) {
    uint8_t buf[12];
    for (uint8_t i = 0; i < 12; i++) {
        buf[i] = (uint8_t)(0x10u + i);
    }
    const uint32_t at0 = load_u32_native(buf);
    for (unsigned off = 1; off <= 8; off++) {
        const uint32_t v = load_u32_native(buf + off);
        CHECK(v != at0); /* different bytes, but every offset is a defined read */
    }
}

TEST(packed_member_access_is_compiler_handled) {
    uint8_t wire[7] = {0x05, 0x78, 0x56, 0x34, 0x12, 0xCD, 0xAB};
    packed_rec_t r;
    memcpy(&r, wire, sizeof r);
    CHECK_EQ(r.id, 5);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    CHECK_EQ(r.value, 0x12345678u);
    CHECK_EQ(r.crc, 0xABCDu);
#endif
}
