#ifndef MPU_GUARD_API_H
#define MPU_GUARD_API_H
#include <stdbool.h>
#include <stdint.h>

#define MPU_RBAR_VALID (1u << 4)
#define MPU_RASR_XN (1u << 28)
#define MPU_RASR_ENABLE 1u

bool mpu_guard(uint32_t stack_lo, uint32_t stack_size, uint32_t guard_size, unsigned region,
               uint32_t *rbar, uint32_t *rasr, uint32_t *usable_lo);
uint64_t mpu_rasr_size(uint32_t rasr);
#endif
