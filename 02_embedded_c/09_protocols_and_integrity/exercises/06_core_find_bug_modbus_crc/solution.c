#include "api.h"

uint16_t modbus_crc16(const uint8_t *p, size_t n) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

static void put_be16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

size_t modbus_read_holding(uint8_t slave, uint16_t first_reg, uint16_t count, uint8_t out[8]) {
    out[0] = slave;
    out[1] = 0x03;
    put_be16(&out[2], first_reg);
    put_be16(&out[4], count);
    const uint16_t crc = modbus_crc16(out, 6);
    out[6] = (uint8_t)crc; /* the CRC goes low byte first, unlike the data fields */
    out[7] = (uint8_t)(crc >> 8);
    return 8;
}

bool modbus_frame_ok(const uint8_t *frame, size_t n) {
    if (n < 4u) {
        return false;
    }
    const uint16_t crc = modbus_crc16(frame, n - 2u);
    return frame[n - 2u] == (uint8_t)crc && frame[n - 1u] == (uint8_t)(crc >> 8);
}
