#include "api.h"

unsigned popcount_loop(uint32_t x) {
    unsigned n = 0;
    while (x != 0u) {
        x &= x - 1u; /* clear the lowest set bit */
        n++;
    }
    return n;
}

unsigned popcount_swar(uint32_t x) {
    x = x - ((x >> 1) & 0x55555555u);                 /* 16 x 2-bit counts */
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u); /*  8 x 4-bit counts */
    x = (x + (x >> 4)) & 0x0F0F0F0Fu;                 /*  4 x 8-bit counts */
    return (unsigned)((x * 0x01010101u) >> 24);       /* sum of the bytes  */
}

unsigned parity32(uint32_t x) {
    x ^= x >> 16;
    x ^= x >> 8;
    x ^= x >> 4;
    x ^= x >> 2;
    x ^= x >> 1;
    return (unsigned)(x & 1u);
}

unsigned hamming_distance(uint32_t a, uint32_t b) { return popcount_swar(a ^ b); }
