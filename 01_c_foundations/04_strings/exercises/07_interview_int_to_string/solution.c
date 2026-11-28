#include <string.h>

#include "api.h"

int i32_to_str(int32_t v, unsigned base, char *buf, size_t size) {
    static const char digits[] = "0123456789abcdef";
    if (base < 2u || base > 16u) {
        return -1;
    }
    char tmp[33]; /* worst case: '-' + 32 binary digits; built from the end */
    char *p = tmp + sizeof tmp;
    uint32_t mag = v < 0 ? 0u - (uint32_t)v : (uint32_t)v; /* defined for INT32_MIN */
    do {
        *--p = digits[mag % base];
        mag /= base;
    } while (mag != 0u);
    if (v < 0) {
        *--p = '-';
    }
    size_t len = (size_t)(tmp + sizeof tmp - p);
    if (size < len + 1u) {
        return -1; /* doesn't fit: buf untouched */
    }
    memcpy(buf, p, len);
    buf[len] = '\0';
    return (int)len;
}
