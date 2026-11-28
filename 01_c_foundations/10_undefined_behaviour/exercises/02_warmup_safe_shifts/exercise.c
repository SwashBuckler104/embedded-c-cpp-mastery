#include "api.h"

uint32_t bit_u32(unsigned n) { return (uint32_t)(1 << n); /* TODO: UB for n == 31 and n >= 32 */ }

uint32_t shl_u32(uint32_t v, unsigned n) { return v << n; /* TODO */ }

uint32_t shr_u32(uint32_t v, unsigned n) { return v >> n; /* TODO */ }

uint32_t mask_lo(unsigned width) { return (1u << width) - 1u; /* TODO */ }
