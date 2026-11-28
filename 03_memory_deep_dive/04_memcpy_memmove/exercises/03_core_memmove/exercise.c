#include "api.h"

void *my_memmove(void *dst, const void *src, size_t n) {
    /* TODO: forward copy is wrong when dst > src and the ranges overlap */
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (n-- > 0u) {
        *d++ = *s++;
    }
    return dst;
}
