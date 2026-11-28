#include "api.h"

void *my_memcpy(void *restrict dst, const void *restrict src, size_t n) {
    (void)src;
    (void)n;
    return dst; /* TODO */
}
