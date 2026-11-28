#include "api.h"

size_t my_strlen(const char *s) {
    const char *p = s;
    while (*p != '\0') {
        p++;
    }
    return (size_t)(p - s);
}

char *my_strcpy(char *restrict dst, const char *restrict src) {
    char *d = dst;
    while ((*d++ = *src++) != '\0') {
    }
    return dst;
}

size_t my_strlcpy(char *restrict dst, const char *restrict src, size_t size) {
    size_t i = 0;
    if (size > 0u) {
        while (i + 1u < size && src[i] != '\0') {
            dst[i] = src[i];
            i++;
        }
        dst[i] = '\0';
    }
    while (src[i] != '\0') { /* finish measuring src */
        i++;
    }
    return i;
}
