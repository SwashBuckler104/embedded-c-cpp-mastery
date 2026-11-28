#include <stdint.h>

#include "api.h"

bool buffer_bytes(size_t count, size_t record_size, size_t header, size_t *out) {
    if (record_size != 0 && count > SIZE_MAX / record_size) {
        return false; /* count * record_size would wrap */
    }
    size_t body = count * record_size;
    if (body > SIZE_MAX - header) {
        return false; /* body + header would wrap */
    }
    *out = body + header;
    return true;
}
