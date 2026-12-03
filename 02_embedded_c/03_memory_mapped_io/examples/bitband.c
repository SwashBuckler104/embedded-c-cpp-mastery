/*
 * bitband.c - Cortex-M3/M4 bit-banding: one alias word per bit, for atomic bit writes
 *
 * Two 1 MB regions (SRAM at 0x20000000 and peripherals at 0x40000000) each
 * have a 32 MB alias region where every WORD maps to one BIT of the original:
 *
 *   alias = alias_base + (byte_offset * 32) + (bit * 4)
 *
 *   SRAM:        0x20000000..0x200FFFFF  ->  alias 0x22000000..0x23FFFFFF
 *   peripherals: 0x40000000..0x400FFFFF  ->  alias 0x42000000..0x43FFFFFF
 *
 * Writing 1 or 0 to the alias word sets or clears that single bit in one
 * bus transaction: an atomic read-modify-write, safe against interrupts,
 * without masking them. (Cortex-M0/M0+/M7/M33 don't have bit-banding.)
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g bitband.c -o bitband && ./bitband
 */
#include <stdint.h>
#include <stdio.h>

static uint32_t bitband_alias(uint32_t addr, unsigned bit) {
    uint32_t region = addr & 0xF0000000u; /* 0x20000000 or 0x40000000 */
    uint32_t offset = addr & 0x000FFFFFu; /* within the 1 MB bit-band region */
    return region + 0x02000000u + offset * 32u + bit * 4u;
}

int main(void) {
    /* A bit in an SRAM word */
    printf("SRAM 0x20000300 bit 2    -> alias 0x%08X\n", (unsigned)bitband_alias(0x20000300u, 2));
    /* GPIOA ODR on an STM32F4 (0x40020014), bit 5: the classic LED pin */
    printf("GPIOA->ODR bit 5         -> alias 0x%08X\n", (unsigned)bitband_alias(0x40020014u, 5));
    /* Bit 7 of the byte at 0x20000001 is bit 15 of the word at 0x20000000 */
    printf("byte 0x20000001 bit 7    -> alias 0x%08X\n", (unsigned)bitband_alias(0x20000001u, 7));
    printf("word 0x20000000 bit 15   -> alias 0x%08X   (the same bit, the same alias)\n",
           (unsigned)bitband_alias(0x20000000u, 15));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   SRAM 0x20000300 bit 2    -> alias 0x22006008
 *   GPIOA->ODR bit 5         -> alias 0x42400294
 *   byte 0x20000001 bit 7    -> alias 0x2200003C
 *   word 0x20000000 bit 15   -> alias 0x2200003C   (the same bit, the same alias)
 */
