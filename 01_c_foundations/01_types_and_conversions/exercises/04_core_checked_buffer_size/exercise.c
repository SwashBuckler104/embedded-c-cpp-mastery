#include "api.h"

bool buffer_bytes(size_t count, size_t record_size, size_t header, size_t *out) {
    /* TODO: detect overflow in both the multiply and the add */
    *out = count * record_size + header;
    return true;
}
