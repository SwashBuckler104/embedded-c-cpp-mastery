/*
 * Exercise 06 - core (25-35 min) - A cursor-based binary parser
 *
 * Telemetry packets arrive as bytes. A neat C idiom for parsing them is a cursor: a pointer
 * that each read advances, passed by address so the caller's cursor moves too. This exercise is
 * mostly about *, ++ and & on a const uint8_t **, and about sequencing.
 *
 *     typedef struct { const uint8_t *pos; const uint8_t *end; bool error; } cursor_t;
 *
 *     uint8_t  cur_u8(cursor_t *c);     // read one byte and advance
 *     uint16_t cur_be16(cursor_t *c);   // big-endian 16-bit
 *     uint32_t cur_be32(cursor_t *c);   // big-endian 32-bit
 *
 * If fewer bytes remain than a read needs, the read returns 0, sets c->error, and leaves pos
 * where it was. Once error is set, every later read returns 0 too. The caller then checks error
 * once at the end, instead of after every field ("sticky error" style).
 *
 * RULES
 *   - Never read at or past end (the checks run under ASan with exact-size buffers).
 *   - Don't write (*c->pos++ << 8) | *c->pos++: two unsequenced modifications of c->pos are
 *     undefined behaviour. GCC's -Wsequence-point rejects it under -Werror. Clang's -Wunsequenced
 *     catches it for plain variables, but Clang 14 misses it through a struct member, and no
 *     sanitizer detects it. Read into named variables, one modification per statement.
 *   - No memcpy and no casting to wider pointer types (alignment and aliasing).
 *
 *   Expected complexity: O(1) per read.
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
#include <stdlib.h>
#include <string.h>

typedef struct {
    const uint8_t *pos;
    const uint8_t *end;
    bool error;
} cursor_t;

/* ===================== YOUR CODE ===================== */

uint8_t cur_u8(cursor_t *c) {
    /* TODO: bounds check, sticky error, read, advance */
    (void)c;
    return 0;
}

uint16_t cur_be16(cursor_t *c) {
    /* TODO */
    (void)c;
    return 0;
}

uint32_t cur_be32(cursor_t *c) {
    /* TODO */
    (void)c;
    return 0;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Bytes remaining is (size_t)(c->end - c->pos). Check it before touching memory.
 *
 * 2. uint8_t hi = *c->pos++; parses as *(c->pos++): read, then advance. -> binds tighter than ++,
 *    which binds tighter than *.
 *
 * 3. Build cur_be32 from two cur_be16 calls in separate statements, but check the full 4 bytes
 *    first, so a short buffer doesn't consume 2 bytes and then fail.
 */
