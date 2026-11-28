#include "api.h"

uint32_t lowest_set_bit(uint32_t x) { return x & (0u - x); }

int fls32(uint32_t x) {
    if (x == 0u) {
        return -1;
    }
    int n = 0;
    if (x >= (1u << 16)) { x >>= 16; n += 16; }
    if (x >= (1u << 8))  { x >>= 8;  n += 8; }
    if (x >= (1u << 4))  { x >>= 4;  n += 4; }
    if (x >= (1u << 2))  { x >>= 2;  n += 2; }
    if (x >= (1u << 1))  { n += 1; }
    return n;
}

int ctz32(uint32_t x) {
    /* The isolated lowest bit is a power of two; its index is its fls. */
    return fls32(lowest_set_bit(x));
}

uint32_t next_pow2(uint32_t x) {
    if (x <= 1u) {
        return 1u;
    }
    if (x > 0x80000000u) {
        return 0u; /* not representable */
    }
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1u;
}
