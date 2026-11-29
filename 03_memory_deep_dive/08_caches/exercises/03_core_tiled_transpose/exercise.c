#include "api.h"

void transpose(int32_t *dst, const int32_t *src, size_t n) {
    /* TODO: correct, but strides through dst a row at a time */
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < n; j++) {
            mem_write(&dst[j * n + i], mem_read(&src[i * n + j]));
        }
    }
}
