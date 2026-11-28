#include "api.h"

uint16_t bswap16(uint16_t x) { return (uint16_t)((x << 8) | (x >> 8)); }

uint32_t bswap32(uint32_t x) {
    return ((x & 0x000000FFu) << 24) | ((x & 0x0000FF00u) << 8) | ((x & 0x00FF0000u) >> 8) |
           ((x & 0xFF000000u) >> 24);
}

uint64_t bswap64(uint64_t x) {
    const uint32_t lo = (uint32_t)(x & 0xFFFFFFFFu);
    const uint32_t hi = (uint32_t)(x >> 32);
    return ((uint64_t)bswap32(lo) << 32) | bswap32(hi);
}
