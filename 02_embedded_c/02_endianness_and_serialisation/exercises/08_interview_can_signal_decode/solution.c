#include "api.h"

static uint64_t mask_of(unsigned length) {
    return (length >= 64u) ? ~0ull : ((1ull << length) - 1ull);
}

uint64_t can_get_intel(const uint8_t data[8], unsigned start_bit, unsigned length) {
    uint64_t frame = 0;
    for (int i = 7; i >= 0; i--) {
        frame = (frame << 8) | data[i]; /* little-endian assembly */
    }
    return (frame >> start_bit) & mask_of(length);
}

uint64_t can_get_motorola(const uint8_t data[8], unsigned start_bit, unsigned length) {
    uint64_t r = 0;
    unsigned pos = start_bit;
    for (unsigned i = 0; i < length; i++) {
        const unsigned bit = (unsigned)(data[pos / 8u] >> (pos % 8u)) & 1u;
        r = (r << 1) | bit;
        if (i + 1u < length) {
            pos = (pos % 8u == 0u) ? pos + 15u : pos - 1u; /* next byte's MSB, or next lower bit */
        }
    }
    return r;
}

int64_t can_to_signed(uint64_t raw, unsigned length) {
    const uint64_t mask = mask_of(length);
    const uint64_t v = raw & mask;
    const uint64_t sign = 1ull << (length - 1u);
    if ((v & sign) == 0u) {
        return (int64_t)v; /* < 2^63: fits */
    }
    /* negative: value = -(two's complement magnitude) = -((~v & mask) + 1) */
    return -(int64_t)(~v & mask) - 1;
}
