#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

static uint8_t sum8(const uint8_t *p, size_t n) {
    unsigned s = 0;
    for (size_t i = 0; i < n; i++) {
        s += p[i];
    }
    return (uint8_t)(0u - s);
}

static uint8_t xor8(const uint8_t *p, size_t n) {
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) {
        x ^= p[i];
    }
    return x;
}

static uint16_t fletcher16(const uint8_t *p, size_t n) {
    unsigned a = 0, b = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + p[i]) % 255u;
        b = (b + a) % 255u;
    }
    return (uint16_t)(b << 8 | a);
}

static uint16_t crc16(const uint8_t *p, size_t n) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint16_t)(p[i] << 8);
        for (int b = 0; b < 8; b++) {
            crc = (uint16_t)((crc & 0x8000u) ? (((unsigned)crc << 1) ^ 0x1021u) : ((unsigned)crc << 1));
        }
    }
    return crc;
}

TEST(predict_detection) {
    const uint8_t sent[] = {0x10, 0x00, 0x30, 0x40};
    const uint8_t errors[5][5] = {
        {0x30, 0x00, 0x10, 0x40},
        {0x18, 0x00, 0x30, 0x40},
        {0x90, 0x00, 0xB0, 0x40},
        {0x00, 0x10, 0x00, 0x30, 0x40},
        {0x10, 0xFF, 0x30, 0x40},
    };
    const size_t len[5] = {4, 4, 4, 5, 4};
    char out[128];
    size_t o = 0;
    for (int i = 0; i < 5; i++) {
        const uint8_t *e = errors[i];
        o += (size_t)snprintf(out + o, sizeof out - o, "%d %d %d %d\n",
                              sum8(e, len[i]) != sum8(sent, 4), xor8(e, len[i]) != xor8(sent, 4),
                              fletcher16(e, len[i]) != fletcher16(sent, 4),
                              crc16(e, len[i]) != crc16(sent, 4));
    }
    REQUIRE(o < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
