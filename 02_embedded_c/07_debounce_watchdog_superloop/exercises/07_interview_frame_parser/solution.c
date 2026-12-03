/*
 * Solution 07 - A byte-by-byte frame parser that resynchronises
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FRAME_SOF 0xAAu
#define FRAME_MAX 32u
#define FRAME_TIMEOUT_MS 10u
typedef enum { PARSE_NONE, PARSE_FRAME, PARSE_ERROR } parse_result_t;
typedef enum { PS_HUNT, PS_LEN, PS_PAYLOAD, PS_SUM } parse_state_t;
typedef struct {
    parse_state_t state;
    uint8_t len, idx, sum;
    uint8_t payload[FRAME_MAX];
    uint32_t last_ms;
    uint32_t errors;
} frame_parser_t;

/* ===================== SOLUTION ===================== */

void parser_init(frame_parser_t *p) {
    p->state = PS_HUNT;
    p->len = p->idx = p->sum = 0;
    p->last_ms = 0;
    p->errors = 0;
}

static parse_result_t fail(frame_parser_t *p) {
    p->errors++;
    p->state = PS_HUNT;
    return PARSE_ERROR;
}

parse_result_t parser_feed(frame_parser_t *p, uint8_t byte, uint32_t now_ms) {
    if (p->state != PS_HUNT && now_ms - p->last_ms > FRAME_TIMEOUT_MS) {
        p->errors++; /* drop the stale partial frame, then treat this byte afresh */
        p->state = PS_HUNT;
    }
    p->last_ms = now_ms;

    switch (p->state) {
    case PS_HUNT:
        if (byte == FRAME_SOF) {
            p->state = PS_LEN;
        }
        return PARSE_NONE;
    case PS_LEN:
        if (byte == 0u || byte > FRAME_MAX) {
            return fail(p);
        }
        p->len = byte;
        p->idx = 0;
        p->sum = byte;
        p->state = PS_PAYLOAD;
        return PARSE_NONE;
    case PS_PAYLOAD:
        p->payload[p->idx++] = byte; /* idx < len <= FRAME_MAX */
        p->sum = (uint8_t)(p->sum + byte);
        if (p->idx == p->len) {
            p->state = PS_SUM;
        }
        return PARSE_NONE;
    case PS_SUM:
        if (byte != p->sum) {
            return fail(p);
        }
        p->state = PS_HUNT;
        return PARSE_FRAME;
    }
    return PARSE_NONE;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_valid_frames_with_garbage_between(void) {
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
    check_eq((uintmax_t)feed(&p, stream, n, &t, last, &last_len), 2, __LINE__);
    check_eq((uintmax_t)last_len, 4, __LINE__);
    check_mem(last, b, 4, __LINE__);
    check_eq((uintmax_t)p.errors, 0, __LINE__);
}

static void test_bad_checksum_and_bad_length_are_rejected_then_resync(void) {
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
    check_eq((uintmax_t)feed(&p, stream, n, &t, last, &last_len), 1, __LINE__);
    check_eq((uintmax_t)last[0], 0x42, __LINE__);
    check_eq((uintmax_t)p.errors, 3, __LINE__);
}

static void test_max_length_payload(void) {
    frame_parser_t p;
    parser_init(&p);
    uint8_t payload[32], stream[64], last[32], last_len = 0;
    for (int i = 0; i < 32; i++) {
        payload[i] = (uint8_t)(i * 7);
    }
    size_t n = make_frame(payload, 32, stream);
    uint32_t t = 0;
    check_eq((uintmax_t)feed(&p, stream, n, &t, last, &last_len), 1, __LINE__);
    check_eq((uintmax_t)last_len, 32, __LINE__);
    check_mem(last, payload, 32, __LINE__);
}

static void test_inter_byte_timeout_drops_the_partial_frame(void) {
    frame_parser_t p;
    parser_init(&p);
    uint32_t t = 100;
    check_eq((uintmax_t)parser_feed(&p, FRAME_SOF, t), (uintmax_t)PARSE_NONE, __LINE__);
    check_eq((uintmax_t)parser_feed(&p, 5, t + 1), (uintmax_t)PARSE_NONE, __LINE__);
    check_eq((uintmax_t)parser_feed(&p, 0x01, t + 2), (uintmax_t)PARSE_NONE, __LINE__);
    /* the sender rebooted; 50 ms later a fresh frame starts */
    const uint8_t a[2] = {7, 8};
    uint8_t stream[8], last[32], last_len = 0;
    size_t n = make_frame(a, 2, stream);
    t += 50;
    check_eq((uintmax_t)feed(&p, stream, n, &t, last, &last_len), 1, __LINE__);
    check_eq((uintmax_t)p.errors, 1, __LINE__);
    check_mem(last, a, 2, __LINE__);
}

int main(void) {
    run("valid frames with garbage between", test_valid_frames_with_garbage_between);
    run("bad checksum and bad length are rejected then resync",
        test_bad_checksum_and_bad_length_are_rejected_then_resync);
    run("max length payload", test_max_length_payload);
    run("inter byte timeout drops the partial frame",
        test_inter_byte_timeout_drops_the_partial_frame);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
