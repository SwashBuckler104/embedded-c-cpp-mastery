#include "api.h"

int i2c_read_regs(uint8_t addr7, uint8_t reg, uint8_t *out, size_t n) {
    /* TODO */
    (void)addr7;
    (void)reg;
    (void)out;
    (void)n;
    return I2C_BAD_ARG;
}

int i2c_write_reg(uint8_t addr7, uint8_t reg, uint8_t value) {
    /* TODO */
    (void)addr7;
    (void)reg;
    (void)value;
    return I2C_BAD_ARG;
}
