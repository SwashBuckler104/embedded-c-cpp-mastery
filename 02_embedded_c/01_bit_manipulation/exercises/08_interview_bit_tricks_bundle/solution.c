#include <string.h>

#include "api.h"

bool is_pow2(uint32_t x) { return (x != 0u) & ((x & (x - 1u)) == 0u); }

void swap_xor(uint32_t *a, uint32_t *b) {
    if (a == b) {
        return; /* XOR-ing an object with itself would zero it */
    }
    *a ^= *b;
    *b ^= *a;
    *a ^= *b;
}

int32_t sign_extend(uint32_t v, unsigned bits) {
    if (bits >= 32u) {
        int32_t r;
        memcpy(&r, &v, sizeof r); /* reinterpret the bits: defined, no conversion */
        return r;
    }
    const uint32_t field = v & ((1u << bits) - 1u);
    const uint32_t m = 1u << (bits - 1u);
    /* field ^ m is in [0, 2^bits) and m <= 2^30, so both fit in int32_t and
     * the subtraction cannot overflow. */
    return (int32_t)(field ^ m) - (int32_t)m;
}

uint32_t round_up8(uint32_t x) {
    const uint32_t low = x & 7u;
    uint32_t hi = x >> 3;
    if (low != 0u) {
        /* increment hi with bitwise ops: flip trailing ones and the first zero */
        uint32_t carry = 1u;
        while (carry != 0u) {
            const uint32_t next = (hi & carry) << 1;
            hi ^= carry;
            carry = next;
        }
    }
    return hi << 3;
}
