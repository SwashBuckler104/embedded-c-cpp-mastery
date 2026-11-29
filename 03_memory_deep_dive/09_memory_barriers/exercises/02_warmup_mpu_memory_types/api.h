#ifndef MPU_TYPES_API_H
#define MPU_TYPES_API_H
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MEM_STRONGLY_ORDERED,
    MEM_DEVICE,
    MEM_NORMAL_WT,
    MEM_NORMAL_WB,
    MEM_NORMAL_NONCACHEABLE,
    MEM_NORMAL_WBWA
} mem_type_t;

uint32_t mpu_type_bits(mem_type_t type, bool shareable);
bool mpu_decode_type(uint32_t rasr, mem_type_t *type, bool *shareable);
#endif
