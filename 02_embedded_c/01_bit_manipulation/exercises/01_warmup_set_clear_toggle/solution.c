#include "api.h"

uint32_t bit_set(uint32_t reg, unsigned n) { return reg | (1u << n); }

uint32_t bit_clear(uint32_t reg, unsigned n) { return reg & ~(1u << n); }

uint32_t bit_toggle(uint32_t reg, unsigned n) { return reg ^ (1u << n); }

bool bit_test(uint32_t reg, unsigned n) { return (reg & (1u << n)) != 0u; }
