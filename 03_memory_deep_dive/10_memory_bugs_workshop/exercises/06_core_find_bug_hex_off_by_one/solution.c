#include "api.h"

int to_hex(const uint8_t *in, size_t n, char *out, size_t cap) {
    static const char kDigits[] = "0123456789ABCDEF";
    if (cap < 2u * n + 1u) { /* two characters per byte, plus the terminator */
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        out[2u * i] = kDigits[in[i] >> 4];
        out[2u * i + 1u] = kDigits[in[i] & 0x0Fu];
    }
    out[2u * n] = '\0';
    return (int)(2u * n);
}
