/*
 * detect_and_swap.c - byte order is how a multi-byte value is laid out in
 * memory. Little-endian (x86, Cortex-M, RISC-V, AArch64 by default) stores
 * the least significant byte at the lowest address; big-endian (network
 * order, many legacy DSPs and PowerPC parts) stores the most significant first.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "emb_test.h"

/* Run-time detection without UB: inspect the first byte through memcpy
 * (or an unsigned char pointer, which may alias anything). */
static bool host_is_little_endian(void) {
    const uint32_t probe = 0x01020304u;
    uint8_t first;
    memcpy(&first, &probe, 1);
    return first == 0x04u;
}

/* Byte swap by shifts and masks: works on any host, and GCC/Clang recognise
 * the pattern and emit a single BSWAP (x86) or REV (ARM) instruction. */
static uint32_t bswap32(uint32_t x) {
    return ((x & 0x000000FFu) << 24) | ((x & 0x0000FF00u) << 8) |
           ((x & 0x00FF0000u) >> 8) | ((x & 0xFF000000u) >> 24);
}

TEST(detection) {
    const bool le = host_is_little_endian();
    printf("host is %s-endian\n", le ? "little" : "big");
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    CHECK(le); /* compile-time answer from GCC/Clang agrees */
#endif
}

TEST(memory_view_of_a_word) {
    const uint32_t v = 0x11223344u;
    uint8_t bytes[4];
    memcpy(bytes, &v, 4);
    if (host_is_little_endian()) {
        const uint8_t want[4] = {0x44, 0x33, 0x22, 0x11};
        CHECK_MEM(bytes, want, 4);
    }
}

TEST(swap) {
    CHECK_EQ(bswap32(0x11223344u), 0x44332211u);
    CHECK_EQ(bswap32(bswap32(0xDEADBEEFu)), 0xDEADBEEFu);
    CHECK_EQ(__builtin_bswap32(0x11223344u), 0x44332211u);
    CHECK_EQ(__builtin_bswap16(0xABCD), 0xCDAB);
}
