#include "api.h"

/* START (or repeated START) plus address byte; on NACK, release the bus. */
static bool address(uint8_t addr7, bool read) {
    i2c_start();
    if (!i2c_write_byte((uint8_t)((unsigned)addr7 << 1 | (read ? 1u : 0u)))) {
        i2c_stop();
        return false;
    }
    return true;
}

int i2c_read_regs(uint8_t addr7, uint8_t reg, uint8_t *out, size_t n) {
    if (n == 0u || addr7 > 0x7Fu || out == NULL) {
        return I2C_BAD_ARG;
    }
    if (!address(addr7, false)) {
        return I2C_NACK_ADDR;
    }
    if (!i2c_write_byte(reg)) {
        i2c_stop();
        return I2C_NACK_DATA;
    }
    if (!address(addr7, true)) { /* repeated START: no STOP in between */
        return I2C_NACK_ADDR;
    }
    for (size_t i = 0; i < n; i++) {
        out[i] = i2c_read_byte(i + 1u < n); /* NACK the last byte */
    }
    i2c_stop();
    return I2C_OK;
}

int i2c_write_reg(uint8_t addr7, uint8_t reg, uint8_t value) {
    if (addr7 > 0x7Fu) {
        return I2C_BAD_ARG;
    }
    if (!address(addr7, false)) {
        return I2C_NACK_ADDR;
    }
    if (!i2c_write_byte(reg) || !i2c_write_byte(value)) {
        i2c_stop();
        return I2C_NACK_DATA;
    }
    i2c_stop();
    return I2C_OK;
}
