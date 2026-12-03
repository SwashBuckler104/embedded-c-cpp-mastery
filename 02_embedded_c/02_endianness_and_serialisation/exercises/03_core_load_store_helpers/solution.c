/*
 * Solution 03 - Endian-explicit load and store helpers
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

uint16_t load_le16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

uint16_t load_be16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }

uint32_t load_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

uint32_t load_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

void store_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

void store_be16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)(v & 0xFFu);
}

void store_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)(v >> 24);
}

void store_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >> 8) & 0xFFu);
    p[3] = (uint8_t)(v & 0xFFu);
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

static void test_loads_at_every_offset(void) {
    uint8_t *buf = malloc(12);
    if (!check(buf != NULL, __LINE__)) return;
    const uint8_t pattern[12] = {0x80, 0x01, 0xF2, 0x03, 0x84, 0x05, 0xF6, 0x07,
                                 0x88, 0x09, 0xFA, 0x0B};
    memcpy(buf, pattern, 12);
    for (unsigned off = 0; off <= 8; off++) {
        const uint8_t *p = buf + off;
        check_eq((uintmax_t)load_le16(p), (uintmax_t)((uint16_t)(p[0] | p[1] << 8)), __LINE__);
        check_eq((uintmax_t)load_be16(p), (uintmax_t)((uint16_t)(p[0] << 8 | p[1])), __LINE__);
        const uint32_t le = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
                            (uint32_t)p[3] << 24;
        check_eq((uintmax_t)load_le32(p), (uintmax_t)le, __LINE__);
        check_eq((uintmax_t)load_be32(p), (uintmax_t)((uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 |
                                   (uint32_t)p[2] << 8 | (uint32_t)p[3]), __LINE__);
    }
    free(buf);
}

static void test_stores_exact_bytes_and_nothing_else(void) {
    uint8_t b[8];
    memset(b, 0xEE, sizeof b);
    store_be32(b + 1, 0x11223344u);
    const uint8_t be[8] = {0xEE, 0x11, 0x22, 0x33, 0x44, 0xEE, 0xEE, 0xEE};
    check_mem(b, be, 8, __LINE__);
    memset(b, 0xEE, sizeof b);
    store_le32(b + 3, 0x11223344u);
    const uint8_t le[8] = {0xEE, 0xEE, 0xEE, 0x44, 0x33, 0x22, 0x11, 0xEE};
    check_mem(b, le, 8, __LINE__);
    memset(b, 0xEE, sizeof b);
    store_be16(b, 0xABCDu);
    store_le16(b + 5, 0xABCDu);
    const uint8_t h[8] = {0xAB, 0xCD, 0xEE, 0xEE, 0xEE, 0xCD, 0xAB, 0xEE};
    check_mem(b, h, 8, __LINE__);
}

static void test_round_trips(void) {
    uint8_t b[4];
    store_le32(b, 0xFEDCBA98u);
    check_eq((uintmax_t)load_le32(b), 0xFEDCBA98u, __LINE__);
    check_eq((uintmax_t)load_be32(b), 0x98BADCFEu, __LINE__);
    store_be16(b, 0x8001u);
    check_eq((uintmax_t)load_be16(b), 0x8001u, __LINE__);
}

int main(void) {
    run("loads at every offset", test_loads_at_every_offset);
    run("stores exact bytes and nothing else", test_stores_exact_bytes_and_nothing_else);
    run("round trips", test_round_trips);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
