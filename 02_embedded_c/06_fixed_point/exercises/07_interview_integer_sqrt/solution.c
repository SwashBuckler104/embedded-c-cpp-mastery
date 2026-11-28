#include "api.h"

uint16_t isqrt32(uint32_t x) {
    uint32_t res = 0;
    uint32_t bit = 1u << 30; /* highest power of four in 32 bits */
    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0u) {
        if (x >= res + bit) {
            x -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return (uint16_t)res;
}

uint32_t isqrt64(uint64_t x) {
    uint64_t res = 0;
    uint64_t bit = 1ull << 62;
    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0u) {
        if (x >= res + bit) {
            x -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)res;
}

uint32_t sqrt_q16(uint32_t x_q16) { return isqrt64((uint64_t)x_q16 << 16); }
