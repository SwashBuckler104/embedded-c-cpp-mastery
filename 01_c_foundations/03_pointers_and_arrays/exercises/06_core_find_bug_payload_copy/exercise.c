#include <string.h>

#include "api.h"

size_t copy_payload(const can_msg_t *m, uint8_t *dst, size_t dst_size) {
    size_t n = sizeof(m->payload); /* worked when payload was uint8_t[8] */
    if (n > dst_size) {
        n = dst_size;
    }
    memcpy(dst, m->payload, n);
    return n;
}
