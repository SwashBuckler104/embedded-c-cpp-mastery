#include "api.h"

static unsigned msb_position(const can_signal_t *s) {
    return s->big_endian ? (unsigned)s->start : (unsigned)s->start + s->length - 1u;
}

static unsigned next_position(const can_signal_t *s, unsigned pos) {
    if (s->big_endian && pos % 8u == 0u) {
        return pos + 15u; /* bit 0 of a byte -> bit 7 of the next byte */
    }
    return pos - 1u;
}

int64_t can_get(const uint8_t data[8], const can_signal_t *s) {
    uint64_t v = 0;
    unsigned pos = msb_position(s);
    for (unsigned k = 0; k < s->length; k++) {
        v = (v << 1) | (((unsigned)data[pos / 8u] >> (pos % 8u)) & 1u);
        if (k + 1u < s->length) {
            pos = next_position(s, pos);
        }
    }
    if (s->is_signed && s->length < 64u && ((v >> (s->length - 1u)) & 1u)) {
        v |= ~0ull << s->length; /* sign-extend */
    }
    return (int64_t)v; /* two's complement on every supported compiler */
}

void can_set(uint8_t data[8], const can_signal_t *s, int64_t value) {
    const uint64_t v = (uint64_t)value;
    unsigned pos = msb_position(s);
    for (unsigned k = 0; k < s->length; k++) {
        const unsigned bit = s->length - 1u - k;
        const uint8_t mask = (uint8_t)(1u << (pos % 8u));
        if ((v >> bit) & 1u) {
            data[pos / 8u] |= mask;
        } else {
            data[pos / 8u] &= (uint8_t)~mask;
        }
        if (k + 1u < s->length) {
            pos = next_position(s, pos);
        }
    }
}
