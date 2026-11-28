#include "api.h"

uint16_t inet_checksum(const uint8_t *data, size_t len) {
    const uint16_t *w = (const uint16_t *)(const void *)data; /* "fast": two bytes at a time */
    uint32_t sum = 0;
    for (size_t i = 0; i < len / 2u; i++) {
        sum += w[i];
    }
    while ((sum >> 16) != 0u) {
        sum = (sum & 0xFFFFu) + (sum >> 16);
    }
    return (uint16_t)~sum;
}
