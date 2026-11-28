#include "api.h"

size_t hexdump_line(const uint8_t *data, size_t n, uint32_t addr, char *out, size_t cap) {
    static const char hex[] = "0123456789abcdef";
    if (n > 16u) {
        return 0;
    }
    size_t len = 61u + n;
    if (cap < len + 1u) {
        return 0;
    }
    char *p = out;
    for (int shift = 28; shift >= 0; shift -= 4) {
        *p++ = hex[(addr >> shift) & 0xFu];
    }
    *p++ = ':';
    *p++ = ' ';
    for (size_t i = 0; i < 16u; i++) {
        if (i < n) {
            *p++ = hex[data[i] >> 4];
            *p++ = hex[data[i] & 0xFu];
        } else {
            *p++ = ' ';
            *p++ = ' ';
        }
        *p++ = ' ';
    }
    *p++ = ' ';
    *p++ = '|';
    for (size_t i = 0; i < n; i++) {
        *p++ = (data[i] >= 0x20u && data[i] <= 0x7Eu) ? (char)data[i] : '.';
    }
    *p++ = '|';
    *p = '\0';
    return len;
}
