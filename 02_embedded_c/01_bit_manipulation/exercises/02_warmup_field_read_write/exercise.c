#include "api.h"

uint32_t field_read(uint32_t reg, unsigned offset, unsigned width) {
    (void)reg;
    (void)offset;
    (void)width;
    return 0; /* TODO */
}

uint32_t field_write(uint32_t reg, unsigned offset, unsigned width, uint32_t value) {
    (void)offset;
    (void)width;
    (void)value;
    return reg; /* TODO */
}
