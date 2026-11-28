#include <stdlib.h>

#include "api.h"

packet_t *packet_create(uint16_t id, const uint8_t *payload, size_t len) {
    /* TODO */
    (void)id;
    (void)payload;
    (void)len;
    return NULL;
}

packet_t *packet_append(packet_t *p, const uint8_t *more, size_t n) {
    /* TODO */
    (void)p;
    (void)more;
    (void)n;
    return NULL;
}

uint32_t packet_checksum(const uint8_t *data, size_t len) {
    /* TODO */
    (void)data;
    (void)len;
    return 0;
}

void packet_destroy(packet_t *p) { free(p); }
