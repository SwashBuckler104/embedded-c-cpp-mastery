#ifndef BITSTREAM_API_H
#define BITSTREAM_API_H
#include <stddef.h>
#include <stdint.h>
uint32_t get_bits(const uint8_t *buf, size_t bit_off, unsigned nbits);
void put_bits(uint8_t *buf, size_t bit_off, unsigned nbits, uint32_t value);
#endif
