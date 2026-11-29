#include "api.h"

static bool is_pow2(uint32_t x) { return x != 0u && (x & (x - 1u)) == 0u; }

static uint32_t log2_u32(uint32_t x) {
    uint32_t n = 0;
    while (x > 1u) {
        x >>= 1;
        n++;
    }
    return n;
}

bool mpu_guard(uint32_t stack_lo, uint32_t stack_size, uint32_t guard_size, unsigned region,
               uint32_t *rbar, uint32_t *rasr, uint32_t *usable_lo) {
    if (!is_pow2(guard_size) || guard_size < 32u || region > 7u) {
        return false;
    }
    const uint64_t stack_hi = (uint64_t)stack_lo + stack_size;
    const uint64_t base = ((uint64_t)stack_lo + guard_size - 1u) & ~((uint64_t)guard_size - 1u);
    if (base + guard_size >= stack_hi) {
        return false; /* no room for the guard plus at least one byte of stack */
    }
    *rbar = (uint32_t)base | MPU_RBAR_VALID | region;
    *rasr = MPU_RASR_XN | (0u << 24) /* AP: no access */ | ((log2_u32(guard_size) - 1u) << 1) |
            MPU_RASR_ENABLE;
    *usable_lo = (uint32_t)(base + guard_size);
    return true;
}

uint64_t mpu_rasr_size(uint32_t rasr) {
    const uint32_t size_field = (rasr >> 1) & 0x1Fu;
    return size_field < 4u ? 0u : 1ull << (size_field + 1u);
}
