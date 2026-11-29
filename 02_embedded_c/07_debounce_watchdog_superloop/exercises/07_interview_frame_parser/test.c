#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Build a frame into out; returns its length. */
static size_t make_frame(const uint8_t *payload, uint8_t len, uint8_t *out) {
    uint8_t sum = len;
    out[0] = FRAME_SOF;
    out[1] = len;
    for (uint8_t i = 0; i < len; i++) {
        out[2 + i] = payload[i];
        sum = (uint8_t)(sum + payload[i]);
    }
    out[2 + len] = sum;
    return (size_t)len + 3u;
}

/* Feed bytes 1 ms apart; count frames; remember the last payload. */
static int feed(frame_parser_t *p, const uint8_t *bytes, size_t n, uint32_t *t, uint8_t *last,
                uint8_t *last_len) {
    int frames = 0;
    for (size_t i = 0; i < n; i++) {
        *t += 1u;
        if (parser_feed(p, bytes[i], *t) == PARSE_FRAME) {
            frames++;
            memcpy(last, p->payload, p->len);
            *last_len = p->len;
        }
    }
    return frames;
}

TEST(valid_frames_with_garbage_between) {
    frame_parser_t p;
    parser_init(&p);
    uint8_t stream[128], last[32], last_len = 0;
    size_t n = 0;
    stream[n++] = 0x13; /* line noise */
    stream[n++] = 0x37;
    const uint8_t a[3] = {1, 2, 3};
    n += make_frame(a, 3, stream + n);
    stream[n++] = 0x00;
    const uint8_t b[4] = {0xAA, 0xAA, 0x55, 0xFF}; /* SOF value inside the payload is fine */
    n += make_frame(b, 4, stream + n);
    uint32_t t = 0;
    CHECK_EQ(feed(&p, stream, n, &t, last, &last_len), 2);
    CHECK_EQ(last_len, 4);
    CHECK_MEM(last, b, 4);
    CHECK_EQ(p.errors, 0);
}

TEST(bad_checksum_and_bad_length_are_rejected_then_resync) {
    frame_parser_t p;
    parser_init(&p);
    uint8_t stream[128], last[32], last_len = 0;
    size_t n = 0;
    const uint8_t a[2] = {9, 9};
    size_t k = make_frame(a, 2, stream + n);
    stream[n + k - 1] ^= 0x01; /* corrupt the checksum */
    n += k;
    stream[n++] = FRAME_SOF;
    stream[n++] = 40; /* LEN too large */
    stream[n++] = FRAME_SOF;
    stream[n++] = 0; /* LEN zero */
    const uint8_t good[1] = {0x42};
    n += make_frame(good, 1, stream + n);
    uint32_t t = 0;
    CHECK_EQ(feed(&p, stream, n, &t, last, &last_len), 1);
    CHECK_EQ(last[0], 0x42);
    CHECK_EQ(p.errors, 3);
}

TEST(max_length_payload) {
    frame_parser_t p;
    parser_init(&p);
    uint8_t payload[32], stream[64], last[32], last_len = 0;
    for (int i = 0; i < 32; i++) {
        payload[i] = (uint8_t)(i * 7);
    }
    size_t n = make_frame(payload, 32, stream);
    uint32_t t = 0;
    CHECK_EQ(feed(&p, stream, n, &t, last, &last_len), 1);
    CHECK_EQ(last_len, 32);
    CHECK_MEM(last, payload, 32);
}

TEST(inter_byte_timeout_drops_the_partial_frame) {
    frame_parser_t p;
    parser_init(&p);
    uint32_t t = 100;
    CHECK_EQ(parser_feed(&p, FRAME_SOF, t), PARSE_NONE);
    CHECK_EQ(parser_feed(&p, 5, t + 1), PARSE_NONE);
    CHECK_EQ(parser_feed(&p, 0x01, t + 2), PARSE_NONE);
    /* the sender rebooted; 50 ms later a fresh frame starts */
    const uint8_t a[2] = {7, 8};
    uint8_t stream[8], last[32], last_len = 0;
    size_t n = make_frame(a, 2, stream);
    t += 50;
    CHECK_EQ(feed(&p, stream, n, &t, last, &last_len), 1);
    CHECK_EQ(p.errors, 1);
    CHECK_MEM(last, a, 2);
}
