#ifndef CRC16_TABLE_API_H
#define CRC16_TABLE_API_H
#include <stddef.h>
#include <stdint.h>

#define CRC16_INIT 0xFFFFu

uint16_t crc16_bitwise(const uint8_t *p, size_t n);
void crc16_table_build(uint16_t table[256]);
uint16_t crc16_update(const uint16_t table[256], uint16_t crc, const uint8_t *p, size_t n);
#endif
