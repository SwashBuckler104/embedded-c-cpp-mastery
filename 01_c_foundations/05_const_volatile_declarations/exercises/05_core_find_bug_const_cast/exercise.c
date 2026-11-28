#include "api.h"

size_t to_upper_copy(const char *src, char *dst, size_t dst_size) {
    /* Upper-case in place first, then copy. */
    char *s = (char *)src;
    for (char *p = s; *p != '\0'; p++) {
        if (*p >= 'a' && *p <= 'z') {
            *p = (char)(*p - 'a' + 'A');
        }
    }
    if (dst_size == 0) {
        return 0;
    }
    size_t n = 0;
    while (s[n] != '\0' && n + 1 < dst_size) {
        dst[n] = s[n];
        n++;
    }
    dst[n] = '\0';
    return n;
}
