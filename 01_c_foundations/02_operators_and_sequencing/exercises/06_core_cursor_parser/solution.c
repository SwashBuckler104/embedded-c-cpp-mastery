/*
 * Solution 06 - A cursor-based binary parser
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const uint8_t *pos;
    const uint8_t *end;
    bool error;
} cursor_t;

/* ===================== SOLUTION ===================== */

static bool take(cursor_t *c, size_t n) {
    if (c->error || (size_t)(c->end - c->pos) < n) {
        c->error = true;
        return false;
    }
    return true;
}

uint8_t cur_u8(cursor_t *c) {
    if (!take(c, 1)) {
        return 0;
    }
    return *c->pos++; /* *(c->pos++): read, then advance */
}

uint16_t cur_be16(cursor_t *c) {
    if (!take(c, 2)) {
        return 0;
    }
    uint8_t hi = *c->pos++; /* one modification of c->pos per statement */
    uint8_t lo = *c->pos++;
    return (uint16_t)((unsigned)hi << 8 | lo);
}

uint32_t cur_be32(cursor_t *c) {
    if (!take(c, 4)) {
        return 0;
    }
    uint32_t hi = cur_be16(c);
    uint32_t lo = cur_be16(c);
    return hi << 16 | lo;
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

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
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

/* Heap copy of exactly n bytes, so ASan flags any read past the end. */
static uint8_t *exact(const uint8_t *src, size_t n) {
    uint8_t *p = malloc(n ? n : 1);
    if (p == NULL) {
        abort();
    }
    if (n != 0) {
        memcpy(p, src, n); /* memcpy with a NULL source is UB even for n == 0 */
    }
    return p;
}

static void test_reads_fields_in_order(void) {
    const uint8_t pkt[] = {0x7E, 0x12, 0x34, 0xDE, 0xAD, 0xBE, 0xEF, 0x01};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    check_eq((uintmax_t)cur_u8(&c), 0x7E, __LINE__);
    check_eq((uintmax_t)cur_be16(&c), 0x1234, __LINE__);
    check_eq((uintmax_t)cur_be32(&c), 0xDEADBEEFu, __LINE__);
    check_eq((uintmax_t)cur_u8(&c), 0x01, __LINE__);
    check(!c.error, __LINE__);
    check_ptr(c.pos, c.end, __LINE__);
    free(b);
}

static void test_short_read_sets_error_and_does_not_advance(void) {
    const uint8_t pkt[] = {0xAA, 0xBB, 0xCC};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    check_eq((uintmax_t)cur_u8(&c), 0xAA, __LINE__);
    check_eq((uintmax_t)cur_be32(&c), 0, __LINE__); /* only 2 bytes left */
    check(c.error, __LINE__);
    check_ptr(c.pos, b + 1, __LINE__);
    free(b);
}

static void test_error_is_sticky(void) {
    const uint8_t pkt[] = {0x01};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    check_eq((uintmax_t)cur_be16(&c), 0, __LINE__);
    check(c.error, __LINE__);
    check_eq((uintmax_t)cur_u8(&c), 0, __LINE__); /* a byte is available, but the error sticks */
    check_ptr(c.pos, b, __LINE__);
    free(b);
}

static void test_empty_buffer(void) {
    uint8_t *b = exact(NULL, 0);
    cursor_t c = {b, b, false};
    check_eq((uintmax_t)cur_u8(&c), 0, __LINE__);
    check(c.error, __LINE__);
    free(b);
}

static void test_high_bit_values(void) {
    const uint8_t pkt[] = {0xFF, 0xFF, 0x80, 0x00, 0x00, 0x01};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    check_eq((uintmax_t)cur_be16(&c), 0xFFFF, __LINE__);
    check_eq((uintmax_t)cur_be32(&c), 0x80000001u, __LINE__);
    check(!c.error, __LINE__);
    free(b);
}

int main(void) {
    run("reads fields in order", test_reads_fields_in_order);
    run("short read sets error, does not advance", test_short_read_sets_error_and_does_not_advance);
    run("error is sticky", test_error_is_sticky);
    run("empty buffer", test_empty_buffer);
    run("high bit values", test_high_bit_values);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
