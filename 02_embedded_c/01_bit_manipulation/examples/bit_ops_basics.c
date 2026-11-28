/*
 * bit_ops_basics.c - the four single-bit operations and multi-bit fields,
 * written the way firmware usually writes them: unsigned types, `u` suffixes,
 * and masks built once.
 *
 *   set     reg |=  mask        OR  forces 1s where mask has 1s
 *   clear   reg &= ~mask        AND with the inverse forces 0s
 *   toggle  reg ^=  mask        XOR flips
 *   test    (reg & mask) != 0
 */
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

#define BIT(n) (1u << (n)) /* 1u: unsigned, so BIT(31) is not a signed overflow */

static inline uint32_t field_mask(unsigned offset, unsigned width) {
    /* width 1..32; written to avoid the UB of 1u << 32 */
    return (0xFFFFFFFFu >> (32u - width)) << offset;
}

static inline uint32_t field_get(uint32_t reg, unsigned offset, unsigned width) {
    return (reg & field_mask(offset, width)) >> offset;
}

static inline uint32_t field_set(uint32_t reg, unsigned offset, unsigned width, uint32_t value) {
    const uint32_t m = field_mask(offset, width);
    return (reg & ~m) | ((value << offset) & m);
}

TEST(single_bits) {
    uint32_t reg = 0;
    reg |= BIT(5);
    CHECK_EQ(reg, 0x20u);
    reg |= BIT(31);
    CHECK_EQ(reg, 0x80000020u);
    reg &= ~BIT(5);
    CHECK_EQ(reg, 0x80000000u);
    reg ^= BIT(0) | BIT(1);
    CHECK_EQ(reg, 0x80000003u);
    CHECK((reg & BIT(1)) != 0u);
    CHECK((reg & BIT(2)) == 0u);
}

TEST(gpio_mode_field) {
    /* STM32-style MODER: 2 bits per pin. Set pin 3 to output (0b01). */
    uint32_t moder = 0xFFFFFFFFu;
    moder = field_set(moder, 3u * 2u, 2u, 0x1u);
    CHECK_EQ(field_get(moder, 6, 2), 0x1u);
    CHECK_EQ(moder, 0xFFFFFF7Fu); /* only bits 7:6 changed */
    CHECK_EQ(field_mask(0, 32), 0xFFFFFFFFu);
    CHECK_EQ(field_mask(28, 4), 0xF0000000u);
}

TEST(promotion_trap_with_small_types) {
    /* ~ on a uint8_t promotes to int first: ~0x0F is 0xFFFFFFF0 as an int,
     * not 0xF0. Narrow explicitly when the result must be 8 bits. */
    const uint8_t flags = 0x0F;
    const int promoted = ~flags;
    CHECK_EQ(promoted, -16);
    const uint8_t inverted = (uint8_t)~flags;
    CHECK_EQ(inverted, 0xF0u);
}
