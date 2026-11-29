#include "api.h"

uint8_t checksum_sum8(const uint8_t *p, size_t n) {
    unsigned sum = 0;
    for (size_t i = 0; i < n; i++) {
        sum += p[i];
    }
    return (uint8_t)(0u - sum);
}

uint8_t checksum_xor8(const uint8_t *p, size_t n) {
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) {
        x ^= p[i];
    }
    return x;
}

uint16_t fletcher16(const uint8_t *p, size_t n) {
    unsigned a = 0, b = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + p[i]) % 255u;
        b = (b + a) % 255u;
    }
    return (uint16_t)(b << 8 | a);
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

bool nmea_valid(const char *sentence) {
    if (sentence[0] != '$') {
        return false;
    }
    uint8_t x = 0;
    const char *c = sentence + 1;
    for (; *c != '\0' && *c != '*'; c++) {
        x ^= (uint8_t)*c;
    }
    if (*c != '*') {
        return false;
    }
    const int hi = hex_value(c[1]);
    const int lo = (hi < 0) ? -1 : hex_value(c[2]);
    return lo >= 0 && (unsigned)(hi << 4 | lo) == x;
}
