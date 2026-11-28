#include "api.h"

void *my_memset(void *dst, int c, size_t n) {
    unsigned char *d = dst;
    const unsigned char v = (unsigned char)c;
    while (n-- > 0u) {
        *d++ = v;
    }
    return dst;
}
