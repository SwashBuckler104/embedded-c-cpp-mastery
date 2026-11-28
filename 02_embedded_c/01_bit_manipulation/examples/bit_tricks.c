/*
 * bit_tricks.c - the classic identities, each one checked. All on unsigned
 * types: these tricks rely on modular (wrap-around) arithmetic, which is only
 * defined for unsigned integers.
 */
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

TEST(lowest_set_bit_identities) {
    const uint32_t x = 0x58u; /* 0101 1000 */
    CHECK_EQ(x & (x - 1u), 0x50u);  /* clear lowest set bit      -> 0101 0000 */
    CHECK_EQ(x & (0u - x), 0x08u);  /* isolate lowest set bit    -> 0000 1000 */
    CHECK_EQ(x | (x - 1u), 0x5Fu);  /* fill the trailing zeros   -> 0101 1111 */
    CHECK_EQ(x ^ (x - 1u), 0x0Fu);  /* mask up to lowest set bit -> 0000 1111 */
}

TEST(power_of_two) {
    /* exactly one bit set <=> x != 0 and clearing the lowest bit leaves 0 */
    const uint32_t vals[] = {1u, 2u, 64u, 0x80000000u};
    for (int i = 0; i < 4; i++) {
        CHECK(vals[i] != 0u && (vals[i] & (vals[i] - 1u)) == 0u);
    }
    CHECK(((96u & 95u) != 0u)); /* 96 is not a power of two */
}

TEST(align_up_down_power_of_two) {
    /* For a power-of-two alignment A, the low log2(A) bits are the offset. */
    const uintptr_t a = 32u;
    CHECK_EQ((uintptr_t)100u & ~(a - 1u), 96u);              /* align down */
    CHECK_EQ(((uintptr_t)100u + a - 1u) & ~(a - 1u), 128u);  /* align up   */
    CHECK_EQ(((uintptr_t)128u + a - 1u) & ~(a - 1u), 128u);  /* already aligned */
    CHECK_EQ((uintptr_t)100u & (a - 1u), 4u);                /* misalignment */
}

TEST(compiler_builtins_map_to_instructions) {
    /* GCC/Clang builtins compile to POPCNT/TZCNT/LZCNT on x86 and CLZ/RBIT
     * on Cortex-M3+. __builtin_ctz/clz are UNDEFINED for 0. */
    CHECK_EQ(__builtin_popcount(0xF0F0u), 8);
    CHECK_EQ(__builtin_ctz(0x08u), 3);
    CHECK_EQ(__builtin_clz(0x00010000u), 15);
    CHECK_EQ(31 - __builtin_clz(1000u), 9); /* floor(log2(1000)) */
    CHECK_EQ(__builtin_parity(0x7u), 1);
}

TEST(xor_swap_and_its_trap) {
    uint32_t a = 3u;
    uint32_t b = 5u;
    a ^= b;
    b ^= a;
    a ^= b;
    CHECK_EQ(a, 5u);
    CHECK_EQ(b, 3u);
    /* If both names refer to the SAME object, the first XOR zeroes it. */
    uint32_t c = 7u;
    uint32_t *p = &c;
    uint32_t *q = &c;
    *p ^= *q;
    *q ^= *p;
    *p ^= *q;
    CHECK_EQ(c, 0u); /* destroyed: use a temporary instead */
}

TEST(sign_extension_of_a_field) {
    /* A 12-bit two's-complement ADC value 0xFFF means -1. Flipping the sign
     * bit maps the field to 0..4095 offset by 2048; subtracting 2048 in
     * signed arithmetic gives the value with no implementation-defined steps
     * (both operands fit comfortably in int32_t). */
    const uint32_t raw = 0xFFEu;  /* -2 in 12 bits */
    const uint32_t m = 1u << 11;  /* sign bit of the field */
    const int32_t v = (int32_t)(raw ^ m) - (int32_t)m;
    CHECK_EQ(v, -2);
}
