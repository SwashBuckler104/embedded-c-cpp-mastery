#ifndef LAZY_CRC_API_H
#define LAZY_CRC_API_H
#include <stddef.h>
#include <stdint.h>
const uint8_t *crc8_table(void);
uint32_t crc8_table_builds(void);
uint8_t crc8(const uint8_t *data, size_t len);
#endif
