#ifndef I2C_REGS_API_H
#define I2C_REGS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Bus primitives, provided by the test. */
void i2c_start(void);
void i2c_stop(void);
bool i2c_write_byte(uint8_t b);
uint8_t i2c_read_byte(bool ack);

enum { I2C_OK = 0, I2C_NACK_ADDR = -1, I2C_NACK_DATA = -2, I2C_BAD_ARG = -3 };
int i2c_read_regs(uint8_t addr7, uint8_t reg, uint8_t *out, size_t n);
int i2c_write_reg(uint8_t addr7, uint8_t reg, uint8_t value);
#endif
