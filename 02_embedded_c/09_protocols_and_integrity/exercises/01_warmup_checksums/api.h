#ifndef CHECKSUMS_API_H
#define CHECKSUMS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint8_t checksum_sum8(const uint8_t *p, size_t n);
uint8_t checksum_xor8(const uint8_t *p, size_t n);
uint16_t fletcher16(const uint8_t *p, size_t n);
bool nmea_valid(const char *sentence);
#endif
