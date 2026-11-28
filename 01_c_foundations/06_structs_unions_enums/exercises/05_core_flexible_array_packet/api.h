#ifndef PACKET_API_H
#define PACKET_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint16_t id;
    uint16_t len;
    uint32_t crc;
    uint8_t data[];
} packet_t;
packet_t *packet_create(uint16_t id, const uint8_t *payload, size_t len);
packet_t *packet_append(packet_t *p, const uint8_t *more, size_t n);
uint32_t packet_checksum(const uint8_t *data, size_t len);
void packet_destroy(packet_t *p);
#endif
