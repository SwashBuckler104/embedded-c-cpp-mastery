#include "api.h"

size_t cobs_max_encoded(size_t n) { return n + n / 254u + 1u; }

size_t cobs_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    if (cap < 1u) {
        return 0;
    }
    size_t code_pos = 0;
    size_t o = 1;
    uint8_t code = 1;
    for (size_t i = 0; i < n; i++) {
        if (in[i] != 0u) {
            if (o >= cap) {
                return 0;
            }
            out[o++] = in[i];
            code++;
        }
        /* close the piece at a zero, or after 254 data bytes if more input follows */
        if (in[i] == 0u || (code == 0xFFu && i + 1u < n)) {
            if (o >= cap) {
                return 0;
            }
            out[code_pos] = code;
            code_pos = o++;
            code = 1;
        }
    }
    out[code_pos] = code;
    return o;
}

bool cobs_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *out_len) {
    size_t i = 0, o = 0;
    *out_len = 0;
    if (n == 0u) {
        return false;
    }
    while (i < n) {
        const uint8_t code = in[i++];
        if (code == 0u) {
            return false;
        }
        for (unsigned k = 1; k < code; k++) {
            if (i >= n || in[i] == 0u || o >= cap) {
                return false;
            }
            out[o++] = in[i++];
        }
        if (code != 0xFFu && i < n) {
            if (o >= cap) {
                return false;
            }
            out[o++] = 0;
        }
    }
    *out_len = o;
    return true;
}
