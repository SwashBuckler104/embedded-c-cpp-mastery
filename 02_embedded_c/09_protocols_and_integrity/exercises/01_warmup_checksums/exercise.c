#include "api.h"

uint8_t checksum_sum8(const uint8_t *p, size_t n) {
    /* TODO */
    uint8_t s = 0;
    for (size_t i = 0; i < n; i++) {
        s = (uint8_t)(s + p[i]);
    }
    return s;
}

uint8_t checksum_xor8(const uint8_t *p, size_t n) {
    /* TODO */
    (void)p;
    (void)n;
    return 0;
}

uint16_t fletcher16(const uint8_t *p, size_t n) {
    /* TODO */
    (void)p;
    (void)n;
    return 0;
}

bool nmea_valid(const char *sentence) {
    /* TODO */
    return sentence[0] == '$';
}
