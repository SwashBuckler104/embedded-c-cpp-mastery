/*
 * Exercise 09 - interview (30-40 min) - Read and write bit fields across byte boundaries
 *
 * Packed protocols (CAN signals, sensor frames, video headers, compressed telemetry) put fields
 * at arbitrary bit offsets, crossing byte boundaries. Implement an MSB-first ("network order")
 * bit reader and writer over a byte buffer.
 *
 *     buf:     [ 1011 0110 ][ 0101 1100 ]
 *     bit no.:   0123 4567    8 9 ...       bit 0 = MSB of byte 0
 *     get_bits(buf, 3, 7) -> bits 3..9 = 1 0110 01 = 0x59
 *
 *     // Return nbits (0..32) bits starting at bit bit_off, MSB-first.
 *     uint32_t get_bits(const uint8_t *buf, size_t bit_off, unsigned nbits);
 *     // Write the low nbits of value at bit_off, MSB-first, leaving other bits unchanged.
 *     void put_bits(uint8_t *buf, size_t bit_off, unsigned nbits, uint32_t value);
 *
 * RULES
 *   - Touch only the bytes that contain the field (the checks puts guard bytes around the buffer
 *     and runs under ASan).
 *   - nbits == 0 returns 0 and writes nothing. nbits == 32 works.
 *   - O(nbits) is fine. O(bytes touched) is better.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

uint32_t get_bits(const uint8_t *buf, size_t bit_off, unsigned nbits) {
    (void)buf;
    (void)bit_off;
    (void)nbits;
    return 0; /* TODO */
}

void put_bits(uint8_t *buf, size_t bit_off, unsigned nbits, uint32_t value) {
    (void)buf;
    (void)bit_off;
    (void)nbits;
    (void)value; /* TODO */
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

/* Reference: one bit at a time. */
static uint32_t ref_get(const uint8_t *buf, size_t off, unsigned n) {
    uint32_t r = 0;
    for (unsigned i = 0; i < n; i++) {
        const size_t p = off + i;
        r = (r << 1) | ((buf[p / 8] >> (7u - p % 8u)) & 1u);
    }
    return r;
}

static void test_example_from_readme(void) {
    const uint8_t buf[2] = {0xB6, 0x5C};
    check_eq((uintmax_t)get_bits(buf, 3, 7), 0x59, __LINE__);
    check_eq((uintmax_t)get_bits(buf, 0, 16), 0xB65C, __LINE__);
    check_eq((uintmax_t)get_bits(buf, 5, 0), 0, __LINE__);
}

static void test_get_matches_reference_everywhere(void) {
    /* Exact-size heap buffer: ASan catches any read past the last byte. */
    enum { N = 9 };
    uint8_t *buf = malloc(N);
    if (!check(buf != NULL, __LINE__)) return;
    const uint8_t init[N] = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x23, 0x45, 0x67, 0x89};
    memcpy(buf, init, N);
    for (unsigned n = 0; n <= 32; n++) {
        for (size_t off = 0; off + n <= N * 8; off++) {
            if (get_bits(buf, off, n) != ref_get(buf, off, n)) {
                check_eq((uintmax_t)get_bits(buf, off, n), (uintmax_t)ref_get(buf, off, n),
                         __LINE__);
                free(buf);
                return;
            }
        }
    }
    free(buf);
}

static void test_put_then_get_and_neighbours_untouched(void) {
    enum { N = 8 };
    for (unsigned n = 1; n <= 32; n++) {
        for (size_t off = 0; off + n <= N * 8; off += 3) {
            uint8_t buf[N];
            uint8_t before[N];
            memset(buf, 0xA5, N);
            memcpy(before, buf, N);
            const uint32_t v = 0x6B3D91F7u & (0xFFFFFFFFu >> (32u - n));
            put_bits(buf, off, n, v);
            if (get_bits(buf, off, n) != v) {
                check_eq((uintmax_t)get_bits(buf, off, n), (uintmax_t)v, __LINE__);
                return;
            }
            /* every bit outside [off, off+n) is unchanged */
            for (size_t p = 0; p < N * 8; p++) {
                if (p >= off && p < off + n) {
                    continue;
                }
                if (ref_get(buf, p, 1) != ref_get(before, p, 1)) {
                    check(0 && "put_bits changed a bit outside the field", __LINE__);
                    return;
                }
            }
        }
    }
}

int main(void) {
    run("example from readme", test_example_from_readme);
    run("get matches reference everywhere", test_get_matches_reference_everywhere);
    run("put then get and neighbours untouched", test_put_then_get_and_neighbours_untouched);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Bit-at-a-time is the safe first version: for each bit i, the byte is (bit_off + i) / 8 and
 *    the bit within it is 7 - ((bit_off + i) % 8).
 *
 * 2. Build the result with r = (r << 1) | bit. A 32-bit field shifts r exactly 32 times in total,
 *    starting from 0, so there's no UB.
 *
 * 3. Byte-at-a-time: take as many bits as remain in the current byte (8 - off % 8, capped at the
 *    bits still needed), mask them out, append, and move to the next byte.
 *
 * FOLLOW-UP QUESTIONS
 *   - How does an Intel-order (little-endian) CAN signal differ from this Motorola-order one?
 *   - Where would memcpy + bswap + shift beat this? What does it cost in buffer slack?
 */
