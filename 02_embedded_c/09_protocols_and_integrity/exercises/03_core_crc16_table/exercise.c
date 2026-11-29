#include "api.h"

uint16_t crc16_bitwise(const uint8_t *p, size_t n) {
    /* TODO */
    (void)p;
    (void)n;
    return CRC16_INIT;
}

void crc16_table_build(uint16_t table[256]) {
    /* TODO */
    for (unsigned i = 0; i < 256u; i++) {
        table[i] = 0;
    }
}

uint16_t crc16_update(const uint16_t table[256], uint16_t crc, const uint8_t *p, size_t n) {
    /* TODO */
    (void)table;
    (void)p;
    (void)n;
    return crc;
}
