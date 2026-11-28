#include "api.h"

uint16_t inet_checksum(const uint8_t *data, size_t len) {
    uint64_t sum = 0;
    size_t i = 0;
    for (; i + 1u < len; i += 2u) {
        sum += ((uint32_t)data[i] << 8) | data[i + 1u]; /* big-endian word from bytes */
    }
    if (i < len) {
        sum += (uint32_t)data[i] << 8; /* odd trailing byte = high half, low half 0 */
    }
    while ((sum >> 16) != 0u) {
        sum = (sum & 0xFFFFu) + (sum >> 16);
    }
    return (uint16_t)~sum;
}
