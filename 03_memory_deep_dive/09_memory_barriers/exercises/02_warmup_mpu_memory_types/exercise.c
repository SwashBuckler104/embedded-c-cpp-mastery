#include "api.h"

uint32_t mpu_type_bits(mem_type_t type, bool shareable) {
    /* TODO */
    (void)shareable;
    return (uint32_t)type << 16;
}

bool mpu_decode_type(uint32_t rasr, mem_type_t *type, bool *shareable) {
    /* TODO */
    (void)rasr;
    *type = MEM_STRONGLY_ORDERED;
    *shareable = true;
    return true;
}
