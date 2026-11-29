#include "api.h"

size_t cobs_max_encoded(size_t n) {
    /* TODO */
    return n + 1u;
}

size_t cobs_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    /* TODO */
    (void)in;
    (void)n;
    (void)out;
    (void)cap;
    return 0;
}

bool cobs_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *out_len) {
    /* TODO */
    (void)in;
    (void)n;
    (void)out;
    (void)cap;
    *out_len = 0;
    return false;
}
