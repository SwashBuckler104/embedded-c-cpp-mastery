/*
 * Solution 05 - Find the bug: casting a byte buffer to a header struct
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

bool parse_header(const uint8_t *p, size_t avail, frame_hdr_t *out) {
    if (avail < FRAME_HDR_SIZE) {
        return false;
    }
    /* Decode from bytes: explicit byte order, any alignment, no aliasing. */
    out->type = (uint16_t)((p[0] << 8) | p[1]);
    out->length = (uint16_t)((p[2] << 8) | p[3]);
    out->seq = ((uint32_t)p[4] << 24) | ((uint32_t)p[5] << 16) | ((uint32_t)p[6] << 8) |
               (uint32_t)p[7];
    return true;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
