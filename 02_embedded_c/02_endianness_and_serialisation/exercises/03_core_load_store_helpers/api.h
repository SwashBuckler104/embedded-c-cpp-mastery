#ifndef LOAD_STORE_API_H
#define LOAD_STORE_API_H
#include <stdint.h>
uint16_t load_le16(const uint8_t *p);
uint16_t load_be16(const uint8_t *p);
uint32_t load_le32(const uint8_t *p);
uint32_t load_be32(const uint8_t *p);
void store_le16(uint8_t *p, uint16_t v);
void store_be16(uint8_t *p, uint16_t v);
void store_le32(uint8_t *p, uint32_t v);
void store_be32(uint8_t *p, uint32_t v);
#endif
