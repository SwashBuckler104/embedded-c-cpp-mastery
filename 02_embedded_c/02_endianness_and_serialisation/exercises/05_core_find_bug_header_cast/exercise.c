/*
 * Exercise 05 - core (15-20 min) - Find the bug: casting a byte buffer to a header struct
 *
 * A parser receives frames whose header is big-endian { uint16_t type; uint16_t length;
 * uint32_t seq; }, followed by the payload. The code in exercise.c casts the receive buffer to
 * a struct pointer. It worked in a demo where the frame started at offset 0 of an aligned
 * buffer, on a big-endian DSP. On the new little-endian Cortex-M target, with frames starting
 * at arbitrary offsets in a ring buffer, it fails in three ways:
 *
 * 1. wrong values (byte order),
 * 2. UBSan: member access within misaligned address ... which requires 4 byte alignment (and a
 *    HardFault on Cortex-M0, where unaligned loads trap),
 * 3. it reads through an frame_hdr_t * that points into a uint8_t array, which violates strict
 *    aliasing.
 *
 *     typedef struct { uint16_t type; uint16_t length; uint32_t seq; } frame_hdr_t;
 *     #define FRAME_HDR_SIZE 8u
 *     // Parse the 8-byte big-endian header at p (any alignment). false if avail < 8.
 *     bool parse_header(const uint8_t *p, size_t avail, frame_hdr_t *out);
 *
 * Fix it without changing the signature.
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

typedef struct {
    uint16_t type;
    uint16_t length;
    uint32_t seq;
} frame_hdr_t;
#define FRAME_HDR_SIZE 8u

/* ===================== YOUR CODE ===================== */

bool parse_header(const uint8_t *p, size_t avail, frame_hdr_t *out) {
    if (avail < FRAME_HDR_SIZE) {
        return false;
    }
    const frame_hdr_t *h = (const frame_hdr_t *)(const void *)p; /* "zero-copy" */
    out->type = h->type;
    out->length = h->length;
    out->seq = h->seq;
    return true;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_decodes_big_endian_at_any_offset(void) {
    static const uint8_t frame[8] = {0x00, 0x07, 0x01, 0x00, 0x00, 0x00, 0x30, 0x39};
    _Alignas(8) uint8_t ring[32];
    for (size_t off = 0; off < 8; off++) {
        memset(ring, 0, sizeof ring);
        memcpy(ring + off, frame, 8);
        frame_hdr_t h;
        check(parse_header(ring + off, 8, &h), __LINE__);
        check_eq((uintmax_t)h.type, 7, __LINE__);
        check_eq((uintmax_t)h.length, 256, __LINE__);
        check_eq((uintmax_t)h.seq, 12345, __LINE__);
    }
}

static void test_short_input_rejected(void) {
    const uint8_t b[7] = {0};
    frame_hdr_t h;
    check(!parse_header(b, 7, &h), __LINE__);
}

int main(void) {
    run("decodes big endian at any offset", test_decodes_big_endian_at_any_offset);
    run("short input rejected", test_short_input_rejected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The struct can describe the decoded header. It must never be laid over the raw bytes.
 *
 * 2. Decode each field from bytes: type = (uint16_t)((p[0] << 8) | p[1]), and so on.
 *
 * 3. memcpy(&hdr, p, 8) fixes alignment and aliasing but not byte order, and it silently depends
 *    on the struct having no padding. Byte-wise decoding fixes all three.
 */
