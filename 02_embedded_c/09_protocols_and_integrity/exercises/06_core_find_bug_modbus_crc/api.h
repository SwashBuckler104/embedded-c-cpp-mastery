#ifndef MODBUS_CRC_API_H
#define MODBUS_CRC_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint16_t modbus_crc16(const uint8_t *p, size_t n);
size_t modbus_read_holding(uint8_t slave, uint16_t first_reg, uint16_t count, uint8_t out[8]);
bool modbus_frame_ok(const uint8_t *frame, size_t n);
#endif
