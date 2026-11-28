#include <string.h>

#include "api.h"

size_t copy_payload(const can_msg_t *m, uint8_t *dst, size_t dst_size) {
    /* The length lives in the message, not in the type of the pointer. */
    size_t n = m->len;
    if (n > dst_size) {
        n = dst_size;
    }
    if (n != 0) {
        memcpy(dst, m->payload, n);
    }
    return n;
}
