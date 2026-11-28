#ifndef PAYLOAD_COPY_API_H
#define PAYLOAD_COPY_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t id;
    uint8_t len;
    const uint8_t *payload;
} can_msg_t;
size_t copy_payload(const can_msg_t *m, uint8_t *dst, size_t dst_size);
#endif
