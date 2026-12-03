/*
 * Exercise 05 - core (25 min) - Variable-length packets with a flexible array member
 *
 * A ground-station tool (host side, where the heap is fine) queues telemetry packets of varying
 * size. A flexible array member puts the payload directly after the header in one allocation:
 * one malloc, one free, and the header and data are adjacent in memory (good for caches, and
 * the packet can be handed to I/O as one block).
 *
 *     typedef struct {
 *         uint16_t id;
 *         uint16_t len;      // payload bytes
 *         uint32_t crc;      // simple checksum, see below
 *         uint8_t  data[];   // flexible array member
 *     } packet_t;
 *
 *     // NULL on failure
 *     packet_t *packet_create(uint16_t id, const uint8_t *payload, size_t len);
 *     // realloc-style: returns the (possibly moved) packet, or NULL with p unchanged
 *     packet_t *packet_append(packet_t *p, const uint8_t *more, size_t n);
 *     // sum of the bytes, then ~
 *     uint32_t  packet_checksum(const uint8_t *data, size_t len);
 *     void      packet_destroy(packet_t *p);
 *
 * RULES
 *   - Allocate offsetof(packet_t, data) + len bytes (or sizeof(packet_t) + len; both are fine,
 *     and a follow-up question at the bottom asks why they can differ).
 *   - len must fit in uint16_t: reject larger payloads (and appends that would exceed 65535) by
 *     returning NULL. A failed packet_append leaves the original packet valid and unchanged.
 *   - crc always matches the current payload. packet_checksum of an empty payload is 0xFFFFFFFF.
 *   - payload may be NULL only when len == 0.
 *
 *   Expected complexity: O(len).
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

typedef struct {
    uint16_t id;
    uint16_t len;
    uint32_t crc;
    uint8_t data[];
} packet_t;

/* ===================== YOUR CODE ===================== */

packet_t *packet_create(uint16_t id, const uint8_t *payload, size_t len) {
    /* TODO */
    (void)id;
    (void)payload;
    (void)len;
    return NULL;
}

packet_t *packet_append(packet_t *p, const uint8_t *more, size_t n) {
    /* TODO */
    (void)p;
    (void)more;
    (void)n;
    return NULL;
}

uint32_t packet_checksum(const uint8_t *data, size_t len) {
    /* TODO */
    (void)data;
    (void)len;
    return 0;
}

void packet_destroy(packet_t *p) { free(p); }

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

static void test_checksum(void) {
    const uint8_t d[] = {1, 2, 3};
    check_eq((uintmax_t)packet_checksum(d, 3), (uintmax_t)(~6u), __LINE__);
    check_eq((uintmax_t)packet_checksum(NULL, 0), 0xFFFFFFFFu, __LINE__);
}

static void test_create_copies_payload(void) {
    const uint8_t d[] = {10, 20, 30, 40};
    packet_t *p = packet_create(0x42, d, sizeof d);
    if (!check(p != NULL, __LINE__)) return;
    check_eq((uintmax_t)p->id, 0x42, __LINE__);
    check_eq((uintmax_t)p->len, 4, __LINE__);
    check_mem(p->data, d, 4, __LINE__);
    check_eq((uintmax_t)p->crc, (uintmax_t)packet_checksum(d, 4), __LINE__);
    packet_destroy(p);
}

static void test_create_empty(void) {
    packet_t *p = packet_create(1, NULL, 0);
    if (!check(p != NULL, __LINE__)) return;
    check_eq((uintmax_t)p->len, 0, __LINE__);
    check_eq((uintmax_t)p->crc, 0xFFFFFFFFu, __LINE__);
    packet_destroy(p);
}

static void test_append_grows_and_updates_crc(void) {
    const uint8_t a[] = {1, 2};
    const uint8_t b[] = {3, 4, 5};
    packet_t *p = packet_create(7, a, sizeof a);
    if (!check(p != NULL, __LINE__)) return;
    packet_t *q = packet_append(p, b, sizeof b);
    if (!check(q != NULL, __LINE__)) return;
    const uint8_t all[] = {1, 2, 3, 4, 5};
    check_eq((uintmax_t)q->len, 5, __LINE__);
    check_mem(q->data, all, 5, __LINE__);
    check_eq((uintmax_t)q->crc, (uintmax_t)packet_checksum(all, 5), __LINE__);
    check_eq((uintmax_t)q->id, 7, __LINE__);
    packet_destroy(q);
}

static void test_size_limits(void) {
    check(packet_create(1, NULL, 65536) == NULL, __LINE__);
    uint8_t *big = calloc(65535, 1);
    if (!check(big != NULL, __LINE__)) return;
    packet_t *p = packet_create(1, big, 65535);
    if (!check(p != NULL, __LINE__)) return;
    const uint8_t one = 9;
    check(packet_append(p, &one, 1) == NULL, __LINE__); /* would exceed 65535 */
    check_eq((uintmax_t)p->len, 65535, __LINE__);                  /* original intact */
    packet_destroy(p);
    free(big);
}

int main(void) {
    run("checksum", test_checksum);
    run("create copies payload", test_create_copies_payload);
    run("create empty", test_create_empty);
    run("append grows and updates crc", test_append_grows_and_updates_crc);
    run("size limits", test_size_limits);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. packet_t *p = malloc(offsetof(packet_t, data) + len);, then fill in the header and
 *    memcpy(p->data, payload, len) (skip the memcpy when len == 0, because payload may be NULL).
 *
 * 2. For packet_append, check p->len + n <= UINT16_MAX before calling realloc. Assign the result
 *    of realloc to a temporary, so the original packet isn't lost if it fails.
 *
 * 3. After realloc succeeds, the old pointer is invalid. Copy the new bytes to q->data + q->len,
 *    then update len and crc.
 *
 * FOLLOW-UP QUESTIONS
 *   Why can sizeof(packet_t) be larger than offsetof(packet_t, data)? (Think about a struct whose
 *   last fixed member is a uint8_t but which also contains a uint32_t.)
 */
