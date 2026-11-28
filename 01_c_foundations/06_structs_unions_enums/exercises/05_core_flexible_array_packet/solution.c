#include <stdlib.h>
#include <string.h>

#include "api.h"

uint32_t packet_checksum(const uint8_t *data, size_t len) {
    uint32_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return ~sum;
}

packet_t *packet_create(uint16_t id, const uint8_t *payload, size_t len) {
    if (len > UINT16_MAX) {
        return NULL;
    }
    packet_t *p = malloc(offsetof(packet_t, data) + len);
    if (p == NULL) {
        return NULL;
    }
    p->id = id;
    p->len = (uint16_t)len;
    if (len != 0) {
        memcpy(p->data, payload, len);
    }
    p->crc = packet_checksum(p->data, len);
    return p;
}

packet_t *packet_append(packet_t *p, const uint8_t *more, size_t n) {
    if (n > (size_t)UINT16_MAX - p->len) {
        return NULL; /* p is untouched and still owned by the caller */
    }
    size_t new_len = p->len + n;
    packet_t *q = realloc(p, offsetof(packet_t, data) + new_len);
    if (q == NULL) {
        return NULL; /* realloc failure leaves p valid */
    }
    if (n != 0) {
        memcpy(q->data + q->len, more, n);
    }
    q->len = (uint16_t)new_len;
    q->crc = packet_checksum(q->data, new_len);
    return q;
}

void packet_destroy(packet_t *p) { free(p); }
