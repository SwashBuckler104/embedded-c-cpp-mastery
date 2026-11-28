#include "api.h"

size_t to_upper_copy(const char *src, char *dst, size_t dst_size) {
    if (dst_size == 0) {
        return 0;
    }
    size_t n = 0;
    while (src[n] != '\0' && n + 1 < dst_size) {
        const char c = src[n];
        dst[n] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
        n++;
    }
    dst[n] = '\0';
    return n;
}
