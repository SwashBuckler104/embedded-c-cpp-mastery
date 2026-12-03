/*
 * bit_ops_basics.c - set, clear, toggle and test bits, and read or write a multi-bit field
 *
 * Written the way firmware writes them: unsigned types, u suffixes, and
 * masks built once.
 *
 *   set     reg |=  mask        OR  forces 1s where mask has 1s
 *   clear   reg &= ~mask        AND with the inverse forces 0s
 *   toggle  reg ^=  mask        XOR flips
 *   test    (reg & mask) != 0
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g bit_ops_basics.c -o bit_ops_basics && ./bit_ops_basics
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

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

int main(void) {
    printf("--- 1. Single bits ---\n");
    uint32_t reg = 0;
    reg |= BIT(5);
    printf("reg |= BIT(5)          -> 0x%08X\n", (unsigned)reg);
    reg |= BIT(31);
    printf("reg |= BIT(31)         -> 0x%08X\n", (unsigned)reg);
    reg &= ~BIT(5);
    printf("reg &= ~BIT(5)         -> 0x%08X\n", (unsigned)reg);
    reg ^= BIT(0) | BIT(1);
    printf("reg ^= BIT(0) | BIT(1) -> 0x%08X\n", (unsigned)reg);
    printf("bit 1 is %s, bit 2 is %s\n", (reg & BIT(1)) != 0u ? "set" : "clear",
           (reg & BIT(2)) != 0u ? "set" : "clear");

    printf("\n--- 2. A 2-bit field: GPIO mode of pin 3 (STM32-style MODER) ---\n");
    uint32_t moder = 0xFFFFFFFFu;
    moder = field_set(moder, 3u * 2u, 2u, 0x1u); /* pin 3 = output (0b01), bits 7:6 */
    printf("field_set(0xFFFFFFFF, 6, 2, 1) = 0x%08X   (only bits 7:6 changed)\n",
           (unsigned)moder);
    printf("field_get(moder, 6, 2)         = %u\n", (unsigned)field_get(moder, 6, 2));
    printf("field_mask(0, 32) = 0x%08X, field_mask(28, 4) = 0x%08X\n",
           (unsigned)field_mask(0, 32), (unsigned)field_mask(28, 4));

    printf("\n--- 3. The promotion trap with small types ---\n");
    /* ~ on a uint8_t promotes to int first: ~0x0F is 0xFFFFFFF0 as an int,
     * not 0xF0. Narrow explicitly when the result must be 8 bits. */
    const uint8_t flags = 0x0F;
    printf("~flags            = %d   (an int, not 0xF0)\n", ~flags);
    printf("(uint8_t)~flags   = 0x%02X\n", (unsigned)(uint8_t)~flags);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Single bits ---
 *   reg |= BIT(5)          -> 0x00000020
 *   reg |= BIT(31)         -> 0x80000020
 *   reg &= ~BIT(5)         -> 0x80000000
 *   reg ^= BIT(0) | BIT(1) -> 0x80000003
 *   bit 1 is set, bit 2 is clear
 *
 *   --- 2. A 2-bit field: GPIO mode of pin 3 (STM32-style MODER) ---
 *   field_set(0xFFFFFFFF, 6, 2, 1) = 0xFFFFFF7F   (only bits 7:6 changed)
 *   field_get(moder, 6, 2)         = 1
 *   field_mask(0, 32) = 0xFFFFFFFF, field_mask(28, 4) = 0xF0000000
 *
 *   --- 3. The promotion trap with small types ---
 *   ~flags            = -16   (an int, not 0xF0)
 *   (uint8_t)~flags   = 0xF0
 */
