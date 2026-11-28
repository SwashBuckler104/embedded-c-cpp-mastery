#include <string.h>

#include "api.h"

static void put_be16(uint8_t *b, uint16_t v) {
    b[0] = (uint8_t)(v >> 8);
    b[1] = (uint8_t)(v & 0xFFu);
}
static void put_be32(uint8_t *b, uint32_t v) {
    b[0] = (uint8_t)(v >> 24);
    b[1] = (uint8_t)((v >> 16) & 0xFFu);
    b[2] = (uint8_t)((v >> 8) & 0xFFu);
    b[3] = (uint8_t)(v & 0xFFu);
}
static uint16_t get_be16(const uint8_t *b) { return (uint16_t)((b[0] << 8) | b[1]); }
static uint32_t get_be32(const uint8_t *b) {
    return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
}
static uint8_t xor_sum(const uint8_t *b, size_t n) {
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) {
        x ^= b[i];
    }
    return x;
}

size_t imu_pack(const imu_packet_t *p, uint8_t *out, size_t out_size) {
    if (out_size < IMU_WIRE_SIZE) {
        return 0;
    }
    out[0] = 0xA5u;
    put_be16(&out[1], p->seq);
    put_be32(&out[3], p->timestamp_us);
    for (size_t i = 0; i < 3; i++) {
        put_be16(&out[7 + 2 * i], (uint16_t)p->gyro[i]); /* modular: defined */
    }
    uint32_t bits;
    memcpy(&bits, &p->temp_c, sizeof bits);
    put_be32(&out[13], bits);
    out[17] = xor_sum(out, 17);
    return IMU_WIRE_SIZE;
}

bool imu_unpack(const uint8_t *in, size_t in_size, imu_packet_t *p) {
    if (in_size < IMU_WIRE_SIZE || in[0] != 0xA5u || xor_sum(in, 17) != in[17]) {
        return false;
    }
    p->seq = get_be16(&in[1]);
    p->timestamp_us = get_be32(&in[3]);
    for (size_t i = 0; i < 3; i++) {
        const uint16_t u = get_be16(&in[7 + 2 * i]);
        memcpy(&p->gyro[i], &u, sizeof u); /* reinterpret, no impl-defined conversion */
    }
    const uint32_t bits = get_be32(&in[13]);
    memcpy(&p->temp_c, &bits, sizeof bits);
    return true;
}
