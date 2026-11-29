#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static void check_vector(const uint8_t *data, size_t n, const uint8_t *enc, size_t en) {
    uint8_t buf[300];
    REQUIRE_EQ(cobs_encode(data, n, buf, sizeof buf), en);
    CHECK_MEM(buf, enc, en);
    for (size_t i = 0; i < en; i++) {
        CHECK_NE(buf[i], 0);
    }
    uint8_t back[300];
    size_t bn = 999;
    REQUIRE(cobs_decode(enc, en, back, sizeof back, &bn));
    REQUIRE_EQ(bn, n);
    CHECK_MEM(back, data, n);
}

#define VEC(d, e) check_vector(d, sizeof d, e, sizeof e)

TEST(short_vectors) {
    static const uint8_t d1[] = {0x00}, e1[] = {0x01, 0x01};
    static const uint8_t d2[] = {0x00, 0x00}, e2[] = {0x01, 0x01, 0x01};
    static const uint8_t d3[] = {0x00, 0x11, 0x00}, e3[] = {0x01, 0x02, 0x11, 0x01};
    static const uint8_t d4[] = {0x11, 0x22, 0x00, 0x33}, e4[] = {0x03, 0x11, 0x22, 0x02, 0x33};
    static const uint8_t d5[] = {0x11, 0x22, 0x33, 0x44}, e5[] = {0x05, 0x11, 0x22, 0x33, 0x44};
    static const uint8_t d6[] = {0x11, 0x00, 0x00, 0x00}, e6[] = {0x02, 0x11, 0x01, 0x01, 0x01};
    VEC(d1, e1);
    VEC(d2, e2);
    VEC(d3, e3);
    VEC(d4, e4);
    VEC(d5, e5);
    VEC(d6, e6);
    static const uint8_t empty_enc[] = {0x01};
    check_vector(d1, 0, empty_enc, 1);
}

TEST(long_vectors) {
    uint8_t d[256], e[260];
    /* 01..FE (254 bytes) -> FF 01..FE */
    for (unsigned i = 0; i < 254; i++) {
        d[i] = (uint8_t)(i + 1);
        e[i + 1] = (uint8_t)(i + 1);
    }
    e[0] = 0xFF;
    check_vector(d, 254, e, 255);
    /* 00..FE (255 bytes) -> 01 FF 01..FE */
    for (unsigned i = 0; i < 255; i++) {
        d[i] = (uint8_t)i;
    }
    e[0] = 0x01;
    e[1] = 0xFF;
    for (unsigned i = 0; i < 254; i++) {
        e[i + 2] = (uint8_t)(i + 1);
    }
    check_vector(d, 255, e, 256);
    /* 01..FF (255 bytes) -> FF 01..FE 02 FF */
    for (unsigned i = 0; i < 255; i++) {
        d[i] = (uint8_t)(i + 1);
    }
    e[0] = 0xFF;
    for (unsigned i = 0; i < 254; i++) {
        e[i + 1] = (uint8_t)(i + 1);
    }
    e[255] = 0x02;
    e[256] = 0xFF;
    check_vector(d, 255, e, 257);
    /* 02..FF 00 (255 bytes) -> FF 02..FF 01 01 */
    for (unsigned i = 0; i < 254; i++) {
        d[i] = (uint8_t)(i + 2);
        e[i + 1] = (uint8_t)(i + 2);
    }
    d[254] = 0x00;
    e[0] = 0xFF;
    e[255] = 0x01;
    e[256] = 0x01;
    check_vector(d, 255, e, 257);
}

TEST(worst_case_size_and_capacity) {
    CHECK_EQ(cobs_max_encoded(0), 1u);
    CHECK_EQ(cobs_max_encoded(254), 256u);
    CHECK_EQ(cobs_max_encoded(1000), 1004u);
    uint8_t d[1000], e[1004];
    for (unsigned i = 0; i < sizeof d; i++) {
        d[i] = (uint8_t)(i % 255u + 1u); /* no zeros: the worst case */
    }
    const size_t en = cobs_encode(d, sizeof d, e, sizeof e);
    CHECK(en > 0u && en <= cobs_max_encoded(sizeof d));
    CHECK_EQ(cobs_encode(d, sizeof d, e, en - 1u), 0u); /* one byte short */
    uint8_t back[1000];
    size_t bn = 0;
    REQUIRE(cobs_decode(e, en, back, sizeof back, &bn));
    CHECK_EQ(bn, sizeof d);
    CHECK_MEM(back, d, sizeof d);
    CHECK(!cobs_decode(e, en, back, sizeof back - 1u, &bn)); /* output too small */
}

TEST(malformed_frames) {
    uint8_t out[16];
    size_t n = 0;
    static const uint8_t has_zero[] = {0x03, 0x11, 0x00};
    static const uint8_t runs_past[] = {0x05, 0x11, 0x22};
    static const uint8_t zero_code[] = {0x00};
    CHECK(!cobs_decode(has_zero, sizeof has_zero, out, sizeof out, &n));
    CHECK(!cobs_decode(runs_past, sizeof runs_past, out, sizeof out, &n));
    CHECK(!cobs_decode(zero_code, sizeof zero_code, out, sizeof out, &n));
    CHECK(!cobs_decode(zero_code, 0, out, sizeof out, &n));
}
