/*
 * detect_and_swap.c - how a multi-byte value is laid out in memory, and how to swap it
 *
 * Little-endian (x86, Cortex-M, RISC-V, AArch64 by default) stores the least
 * significant byte at the lowest address. Big-endian (network byte order,
 * some DSPs and PowerPC parts) stores the most significant byte first.
 *
 *   0x11223344 in memory:   address  +0  +1  +2  +3
 *                    little-endian   44  33  22  11
 *                       big-endian   11  22  33  44
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g detect_and_swap.c -o detect_and_swap && ./detect_and_swap
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

int main(void) {
    printf("--- 1. Which byte order is this machine? ---\n");
    printf("this machine is %s-endian\n", host_is_little_endian() ? "little" : "big");

    printf("\n--- 2. The bytes of 0x11223344 in memory ---\n");
    const uint32_t v = 0x11223344u;
    uint8_t bytes[4];
    memcpy(bytes, &v, 4);
    printf("address +0..+3: %02X %02X %02X %02X\n", bytes[0], bytes[1], bytes[2], bytes[3]);

    printf("\n--- 3. Swapping the byte order ---\n");
    printf("bswap32(0x11223344)            = 0x%08X\n", (unsigned)bswap32(0x11223344u));
    printf("bswap32(bswap32(0xDEADBEEF))   = 0x%08X   (swapping twice gives it back)\n",
           (unsigned)bswap32(bswap32(0xDEADBEEFu)));
    printf("__builtin_bswap32(0x11223344)  = 0x%08X   (the compiler's version)\n",
           (unsigned)__builtin_bswap32(0x11223344u));
    printf("__builtin_bswap16(0xABCD)      = 0x%04X\n", (unsigned)__builtin_bswap16(0xABCD));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Which byte order is this machine? ---
 *   this machine is little-endian
 *
 *   --- 2. The bytes of 0x11223344 in memory ---
 *   address +0..+3: 44 33 22 11
 *
 *   --- 3. Swapping the byte order ---
 *   bswap32(0x11223344)            = 0x44332211
 *   bswap32(bswap32(0xDEADBEEF))   = 0xDEADBEEF   (swapping twice gives it back)
 *   __builtin_bswap32(0x11223344)  = 0x44332211   (the compiler's version)
 *   __builtin_bswap16(0xABCD)      = 0xCDAB
 */
