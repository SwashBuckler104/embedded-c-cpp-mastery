#include "api.h"

static uint32_t low_mask(unsigned width) { return 0xFFFFFFFFu >> (32u - width); }

uint32_t field_read(uint32_t reg, unsigned offset, unsigned width) {
    return (reg >> offset) & low_mask(width);
}

uint32_t field_write(uint32_t reg, unsigned offset, unsigned width, uint32_t value) {
    const uint32_t m = low_mask(width);
    return (reg & ~(m << offset)) | ((value & m) << offset);
}
