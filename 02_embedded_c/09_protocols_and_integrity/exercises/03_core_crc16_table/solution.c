#include "api.h"

#define POLY 0x1021u

uint16_t crc16_bitwise(const uint8_t *p, size_t n) {
    uint16_t crc = CRC16_INIT;
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint16_t)(p[i] << 8);
        for (int b = 0; b < 8; b++) {
            crc = (uint16_t)((crc & 0x8000u) ? (((unsigned)crc << 1) ^ POLY) : ((unsigned)crc << 1));
        }
    }
    return crc;
}

void crc16_table_build(uint16_t table[256]) {
    for (unsigned i = 0; i < 256u; i++) {
        uint16_t c = (uint16_t)(i << 8);
        for (int b = 0; b < 8; b++) {
            c = (uint16_t)((c & 0x8000u) ? (((unsigned)c << 1) ^ POLY) : ((unsigned)c << 1));
        }
        table[i] = c;
    }
}

uint16_t crc16_update(const uint16_t table[256], uint16_t crc, const uint8_t *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
        crc = (uint16_t)((crc << 8) ^ table[(crc >> 8) ^ p[i]]);
    }
    return crc;
}
