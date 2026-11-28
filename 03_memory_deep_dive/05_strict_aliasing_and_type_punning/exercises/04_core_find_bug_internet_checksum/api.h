#ifndef INET_CSUM_API_H
#define INET_CSUM_API_H
#include <stddef.h>
#include <stdint.h>
uint16_t inet_checksum(const uint8_t *data, size_t len);
#endif
