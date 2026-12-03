/*
 * Solution 05 - Variable-length packets with a flexible array member
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

uint32_t packet_checksum(const uint8_t *data, size_t len) {
    uint32_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return ~sum;
}

packet_t *packet_create(uint16_t id, const uint8_t *payload, size_t len) {
    if (len > UINT16_MAX) {
        return NULL;
    }
    packet_t *p = malloc(offsetof(packet_t, data) + len);
    if (p == NULL) {
        return NULL;
    }
    p->id = id;
    p->len = (uint16_t)len;
    if (len != 0) {
        memcpy(p->data, payload, len);
    }
    p->crc = packet_checksum(p->data, len);
    return p;
}

packet_t *packet_append(packet_t *p, const uint8_t *more, size_t n) {
    if (n > (size_t)UINT16_MAX - p->len) {
        return NULL; /* p is untouched and still owned by the caller */
    }
    size_t new_len = p->len + n;
    packet_t *q = realloc(p, offsetof(packet_t, data) + new_len);
    if (q == NULL) {
        return NULL; /* realloc failure leaves p valid */
    }
    if (n != 0) {
        memcpy(q->data + q->len, more, n);
    }
    q->len = (uint16_t)new_len;
    q->crc = packet_checksum(q->data, new_len);
    return q;
}

void packet_destroy(packet_t *p) { free(p); }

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
