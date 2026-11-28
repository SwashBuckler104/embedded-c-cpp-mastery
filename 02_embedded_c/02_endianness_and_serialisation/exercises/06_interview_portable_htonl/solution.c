#include <string.h>

#include "api.h"

uint32_t my_htonl(uint32_t host) {
    const uint8_t b[4] = {(uint8_t)(host >> 24), (uint8_t)((host >> 16) & 0xFFu),
                          (uint8_t)((host >> 8) & 0xFFu), (uint8_t)(host & 0xFFu)};
    uint32_t net;
    memcpy(&net, b, sizeof net); /* those bytes, viewed as a native value */
    return net;
}

uint32_t my_ntohl(uint32_t net) { return my_htonl(net); /* the same involution */ }

uint16_t my_htons(uint16_t host) {
    const uint8_t b[2] = {(uint8_t)(host >> 8), (uint8_t)(host & 0xFFu)};
    uint16_t net;
    memcpy(&net, b, sizeof net);
    return net;
}

uint16_t my_ntohs(uint16_t net) { return my_htons(net); }
