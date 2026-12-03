/*
 * Exercise 04 - core (30-40 min) - COBS: framing with a fixed, tiny overhead
 *
 * Consistent Overhead Byte Stuffing removes every 0x00 from a packet, so 0x00 can mark the end
 * of each frame on the wire. A receiver that loses sync just discards bytes until the next
 * zero. The overhead is one byte, plus one more per 254 bytes of payload, however unlucky the
 * data.
 *
 * The encoding splits the data at each zero. Each piece becomes a code byte (the piece's length
 * + 1) followed by the piece's non-zero bytes; the zero itself is implied. A code of 0xFF means
 * 254 data bytes with no implied zero after them. The final piece has no implied zero either.
 *
 *     data:     11 22 00 33          ->  03 11 22 02 33
 *     data:     11 00 00 00          ->  02 11 01 01 01
 *     data:     00                   ->  01 01
 *     data:     (empty)              ->  01
 *     data:     01 02 ... FE (254)   ->  FF 01 02 ... FE
 *     data:     01 02 ... FF (255)   ->  FF 01 02 ... FE 02 FF
 *
 * The functions below work on one frame without its 0x00 delimiter.
 *
 *     // Worst-case encoded size for n data bytes: n + n / 254 + 1.
 *     size_t cobs_max_encoded(size_t n);
 *
 *     // Encode n bytes. Returns the encoded length, or 0 if it wouldn't fit in cap.
 *     size_t cobs_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap);
 *
 *     // Decode a frame. Returns false on malformed input (empty, contains 0x00, a code byte that
 *     // points past the end) or if the result wouldn't fit in cap.
 *     bool cobs_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *out_len);
 *
 * Expected complexity: O(n), single pass, no extra buffer. When encoding, reserve the code
 * byte's position and fill it in once the piece's length is known.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

size_t cobs_max_encoded(size_t n) {
    /* TODO */
    return n + 1u;
}

size_t cobs_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    /* TODO */
    (void)in;
    (void)n;
    (void)out;
    (void)cap;
    return 0;
}

bool cobs_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *out_len) {
    /* TODO */
    (void)in;
    (void)n;
    (void)out;
    (void)cap;
    *out_len = 0;
    return false;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void check_vector(const uint8_t *data, size_t n, const uint8_t *enc, size_t en) {
    uint8_t buf[300];
    if (!check_eq((uintmax_t)cobs_encode(data, n, buf, sizeof buf), (uintmax_t)en,
                  __LINE__)) return;
    check_mem(buf, enc, en, __LINE__);
    for (size_t i = 0; i < en; i++) {
        check((uintmax_t)buf[i] != 0, __LINE__);
    }
    uint8_t back[300];
    size_t bn = 999;
    if (!check(cobs_decode(enc, en, back, sizeof back, &bn), __LINE__)) return;
    if (!check_eq((uintmax_t)bn, (uintmax_t)n, __LINE__)) return;
    check_mem(back, data, n, __LINE__);
}

#define VEC(d, e) check_vector(d, sizeof d, e, sizeof e)

static void test_short_vectors(void) {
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

static void test_long_vectors(void) {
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

static void test_worst_case_size_and_capacity(void) {
    check_eq((uintmax_t)cobs_max_encoded(0), 1u, __LINE__);
    check_eq((uintmax_t)cobs_max_encoded(254), 256u, __LINE__);
    check_eq((uintmax_t)cobs_max_encoded(1000), 1004u, __LINE__);
    uint8_t d[1000], e[1004];
    for (unsigned i = 0; i < sizeof d; i++) {
        d[i] = (uint8_t)(i % 255u + 1u); /* no zeros: the worst case */
    }
    const size_t en = cobs_encode(d, sizeof d, e, sizeof e);
    check(en > 0u && en <= cobs_max_encoded(sizeof d), __LINE__);
    check_eq((uintmax_t)cobs_encode(d, sizeof d, e, en - 1u), 0u, __LINE__); /* one byte short */
    uint8_t back[1000];
    size_t bn = 0;
    if (!check(cobs_decode(e, en, back, sizeof back, &bn), __LINE__)) return;
    check_eq((uintmax_t)bn, (uintmax_t)(sizeof d), __LINE__);
    check_mem(back, d, sizeof d, __LINE__);
    check(!cobs_decode(e, en, back, sizeof back - 1u, &bn), __LINE__); /* output too small */
}

static void test_malformed_frames(void) {
    uint8_t out[16];
    size_t n = 0;
    static const uint8_t has_zero[] = {0x03, 0x11, 0x00};
    static const uint8_t runs_past[] = {0x05, 0x11, 0x22};
    static const uint8_t zero_code[] = {0x00};
    check(!cobs_decode(has_zero, sizeof has_zero, out, sizeof out, &n), __LINE__);
    check(!cobs_decode(runs_past, sizeof runs_past, out, sizeof out, &n), __LINE__);
    check(!cobs_decode(zero_code, sizeof zero_code, out, sizeof out, &n), __LINE__);
    check(!cobs_decode(zero_code, 0, out, sizeof out, &n), __LINE__);
}

int main(void) {
    run("short vectors", test_short_vectors);
    run("long vectors", test_long_vectors);
    run("worst case size and capacity", test_worst_case_size_and_capacity);
    run("malformed frames", test_malformed_frames);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Encoding: keep code_pos (where the current code byte goes) and code (starting at 1). A
 *    non-zero byte is copied and increments code. A zero writes code at code_pos and starts a new
 *    piece. When code reaches 0xFF and more input remains, close the piece the same way.
 *
 * 2. Decoding: read a code, copy code - 1 bytes (each must exist and be non-zero), and then output
 *    a zero only if code != 0xFF and there is more input.
 */
