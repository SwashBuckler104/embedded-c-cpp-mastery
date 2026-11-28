#include "api.h"

uint32_t get_bits(const uint8_t *buf, size_t bit_off, unsigned nbits) {
    uint32_t r = 0;
    unsigned remaining = nbits;
    size_t pos = bit_off;
    while (remaining > 0u) {
        const unsigned in_byte = (unsigned)(pos % 8u);   /* bits already consumed in this byte */
        unsigned take = 8u - in_byte;                    /* bits available in this byte */
        if (take > remaining) {
            take = remaining;
        }
        const unsigned shift = 8u - in_byte - take;      /* align the chunk to bit 0 */
        const uint32_t chunk = ((uint32_t)buf[pos / 8u] >> shift) & ((1u << take) - 1u);
        r = (r << take) | chunk; /* take <= 8: no shift is ever >= 32 */
        remaining -= take;
        pos += take;
    }
    return r;
}

void put_bits(uint8_t *buf, size_t bit_off, unsigned nbits, uint32_t value) {
    unsigned remaining = nbits;
    size_t pos = bit_off;
    while (remaining > 0u) {
        const unsigned in_byte = (unsigned)(pos % 8u);
        unsigned take = 8u - in_byte;
        if (take > remaining) {
            take = remaining;
        }
        const unsigned shift = 8u - in_byte - take;
        const uint32_t mask = (1u << take) - 1u;
        const uint32_t chunk = (value >> (remaining - take)) & mask; /* next MSB-first chunk */
        uint8_t *b = &buf[pos / 8u];
        *b = (uint8_t)((*b & ~(mask << shift)) | (chunk << shift));
        remaining -= take;
        pos += take;
    }
}
