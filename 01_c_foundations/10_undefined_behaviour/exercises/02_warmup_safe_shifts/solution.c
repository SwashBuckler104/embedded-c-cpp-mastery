#include "api.h"

uint32_t bit_u32(unsigned n) { return (n < 32u) ? (1u << n) : 0u; }

uint32_t shl_u32(uint32_t v, unsigned n) { return (n < 32u) ? (v << n) : 0u; }

uint32_t shr_u32(uint32_t v, unsigned n) { return (n < 32u) ? (v >> n) : 0u; }

uint32_t mask_lo(unsigned width) {
    if (width == 0u) {
        return 0u;
    }
    if (width >= 32u) {
        return 0xFFFFFFFFu;
    }
    return 0xFFFFFFFFu >> (32u - width);
}
