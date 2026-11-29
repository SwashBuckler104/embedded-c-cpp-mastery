#include "api.h"

bool mpu_guard(uint32_t stack_lo, uint32_t stack_size, uint32_t guard_size, unsigned region,
               uint32_t *rbar, uint32_t *rasr, uint32_t *usable_lo) {
    /* TODO: alignment, encoding, validation */
    (void)stack_size;
    *rbar = stack_lo | region;
    *rasr = guard_size | MPU_RASR_ENABLE;
    *usable_lo = stack_lo + guard_size;
    return true;
}

uint64_t mpu_rasr_size(uint32_t rasr) {
    /* TODO */
    (void)rasr;
    return 0;
}
