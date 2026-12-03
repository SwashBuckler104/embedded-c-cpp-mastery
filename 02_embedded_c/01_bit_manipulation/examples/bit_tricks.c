/*
 * bit_tricks.c - the classic bit identities, each one shown on a real value
 *
 * All of them use unsigned types: they rely on wrap-around arithmetic, which
 * is only defined for unsigned integers.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g bit_tricks.c -o bit_tricks && ./bit_tricks
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static int is_pow2(uint32_t x) {
    return x != 0u && (x & (x - 1u)) == 0u; /* exactly one bit set */
}

int main(void) {
    printf("--- 1. Tricks with the lowest set bit (x = 0x58 = 0101 1000) ---\n");
    const uint32_t x = 0x58u;
    printf("x & (x - 1)  = 0x%02X   clear the lowest set bit    0101 0000\n",
           (unsigned)(x & (x - 1u)));
    printf("x & -x       = 0x%02X   keep only the lowest bit    0000 1000\n",
           (unsigned)(x & (0u - x)));
    printf("x | (x - 1)  = 0x%02X   fill the trailing zeros     0101 1111\n",
           (unsigned)(x | (x - 1u)));
    printf("x ^ (x - 1)  = 0x%02X   mask up to the lowest bit   0000 1111\n",
           (unsigned)(x ^ (x - 1u)));

    printf("\n--- 2. Power of two: exactly one bit set ---\n");
    const uint32_t vals[] = {1u, 64u, 96u, 0x80000000u, 0u};
    for (int i = 0; i < 5; i++) {
        printf("is_pow2(%u) = %d\n", (unsigned)vals[i], is_pow2(vals[i]));
    }

    printf("\n--- 3. Align up and down to a power of two (A = 32) ---\n");
    const uintptr_t a = 32u;
    printf("100 aligned down = %u, aligned up = %u, offset = %u\n",
           (unsigned)(100u & ~(a - 1u)), (unsigned)((100u + a - 1u) & ~(a - 1u)),
           (unsigned)(100u & (a - 1u)));
    printf("128 aligned up   = %u   (already aligned: unchanged)\n",
           (unsigned)((128u + a - 1u) & ~(a - 1u)));

    printf("\n--- 4. Compiler builtins: one instruction each ---\n");
    /* POPCNT/TZCNT/LZCNT on x86, CLZ/RBIT on Cortex-M3 and up.
     * __builtin_ctz(0) and __builtin_clz(0) are UNDEFINED: check for 0 first. */
    printf("__builtin_popcount(0xF0F0)   = %d   (bits set)\n", __builtin_popcount(0xF0F0u));
    printf("__builtin_ctz(0x08)          = %d   (trailing zeros)\n", __builtin_ctz(0x08u));
    printf("__builtin_clz(0x00010000)    = %d  (leading zeros)\n", __builtin_clz(0x00010000u));
    printf("31 - __builtin_clz(1000)     = %d   (floor(log2(1000)))\n", 31 - __builtin_clz(1000u));
    printf("__builtin_parity(0x7)        = %d   (odd number of bits set)\n",
           __builtin_parity(0x7u));

    printf("\n--- 5. The XOR swap, and its trap ---\n");
    uint32_t p = 3u;
    uint32_t q = 5u;
    p ^= q;
    q ^= p;
    p ^= q;
    printf("swapped 3 and 5: p = %u, q = %u\n", (unsigned)p, (unsigned)q);
    uint32_t c = 7u;
    uint32_t *pa = &c;
    uint32_t *pb = &c; /* both point at the SAME object */
    *pa ^= *pb;        /* c ^ c = 0: the value is gone */
    *pb ^= *pa;
    *pa ^= *pb;
    printf("\"swapping\" c with itself: c = %u   (destroyed: use a temporary)\n", (unsigned)c);

    printf("\n--- 6. Sign-extending a 12-bit field ---\n");
    /* A 12-bit two's-complement ADC value: 0xFFE means -2. Flip the sign bit,
     * then subtract it, in signed arithmetic: no implementation-defined steps. */
    const uint32_t raw = 0xFFEu;
    const uint32_t m = 1u << 11; /* the field's sign bit */
    const int32_t v = (int32_t)(raw ^ m) - (int32_t)m;
    printf("raw 0x%03X as a signed 12-bit value = %d\n", (unsigned)raw, (int)v);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Tricks with the lowest set bit (x = 0x58 = 0101 1000) ---
 *   x & (x - 1)  = 0x50   clear the lowest set bit    0101 0000
 *   x & -x       = 0x08   keep only the lowest bit    0000 1000
 *   x | (x - 1)  = 0x5F   fill the trailing zeros     0101 1111
 *   x ^ (x - 1)  = 0x0F   mask up to the lowest bit   0000 1111
 *
 *   --- 2. Power of two: exactly one bit set ---
 *   is_pow2(1) = 1
 *   is_pow2(64) = 1
 *   is_pow2(96) = 0
 *   is_pow2(2147483648) = 1
 *   is_pow2(0) = 0
 *
 *   --- 3. Align up and down to a power of two (A = 32) ---
 *   100 aligned down = 96, aligned up = 128, offset = 4
 *   128 aligned up   = 128   (already aligned: unchanged)
 *
 *   --- 4. Compiler builtins: one instruction each ---
 *   __builtin_popcount(0xF0F0)   = 8   (bits set)
 *   __builtin_ctz(0x08)          = 3   (trailing zeros)
 *   __builtin_clz(0x00010000)    = 15  (leading zeros)
 *   31 - __builtin_clz(1000)     = 9   (floor(log2(1000)))
 *   __builtin_parity(0x7)        = 1   (odd number of bits set)
 *
 *   --- 5. The XOR swap, and its trap ---
 *   swapped 3 and 5: p = 5, q = 3
 *   "swapping" c with itself: c = 0   (destroyed: use a temporary)
 *
 *   --- 6. Sign-extending a 12-bit field ---
 *   raw 0xFFE as a signed 12-bit value = -2
 */
