/*
 * Exercise 03 - core (15-20 min) - Find the bug: multi-frame reassembly that trusts the sender
 *
 * A CAN transport layer (in the style of ISO-TP) receives long messages in chunks. The first
 * frame announces the total length, and the consecutive frames carry the data, which is
 * reassembled into a caller-provided buffer:
 *
 *     typedef struct {
 *         uint8_t *buf;
 *         size_t cap, len, expected;
 *         bool active;
 *     } reasm_t;
 *
 *     void reasm_init(reasm_t *r, uint8_t *buf, size_t cap);
 *     bool reasm_start(reasm_t *r, size_t total_len);                // first frame
 *     bool reasm_add(reasm_t *r, const uint8_t *chunk, size_t n);    // consecutive frame
 *     bool reasm_complete(const reasm_t *r);
 *
 * Tests with well-behaved senders all pass. A misbehaving node announced a 70-byte message
 * to a receiver with a 64-byte buffer, and the receiver's state was corrupted. Build with
 * -fsanitize=address (the command below) to see heap-buffer-overflow. Without ASan, the checks
 * look at a guard region after the buffer instead. Fix reasm_add.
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

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in. */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t len;
    size_t expected;
    bool active;
} reasm_t;

/* ===================== YOUR CODE ===================== */

void reasm_init(reasm_t *r, uint8_t *buf, size_t cap) {
    *r = (reasm_t){.buf = buf, .cap = cap};
}

bool reasm_start(reasm_t *r, size_t total_len) {
    r->expected = total_len;
    r->len = 0;
    r->active = true;
    return true;
}

bool reasm_add(reasm_t *r, const uint8_t *chunk, size_t n) {
    if (!r->active || r->len + n > r->expected) {
        return false;
    }
    memcpy(r->buf + r->len, chunk, n);
    r->len += n;
    return true;
}

bool reasm_complete(const reasm_t *r) { return r->active && r->len == r->expected; }

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* Exact-size buffer under ASan; a hand-checked guard region otherwise. */
#ifdef HAVE_ASAN
#define GUARD 0
#else
#define GUARD 32
#endif

static uint8_t *alloc_buf(size_t cap) {
    uint8_t *p = malloc(cap + GUARD);
    if (p == NULL) {
        abort();
    }
    memset(p, 0xA5, cap + GUARD);
    return p;
}

static bool guard_ok(const uint8_t *p, size_t cap) {
#if GUARD == 0
    (void)p;
    (void)cap;
    return true; /* ASan watches the bytes after the buffer instead */
#else
    for (size_t i = 0; i < GUARD; i++) {
        if (p[cap + i] != 0xA5) {
            return false;
        }
    }
    return true;
#endif
}

static void test_well_behaved_sender(void) {
    uint8_t *buf = alloc_buf(64);
    reasm_t r;
    reasm_init(&r, buf, 64);
    const uint8_t chunk[7] = {1, 2, 3, 4, 5, 6, 7};
    check(reasm_start(&r, 20), __LINE__);
    check(reasm_add(&r, chunk, 7), __LINE__);
    check(reasm_add(&r, chunk, 7), __LINE__);
    check(!reasm_complete(&r), __LINE__);
    check(!reasm_add(&r, chunk, 7), __LINE__); /* would exceed the announced 20 */
    check(reasm_add(&r, chunk, 6), __LINE__);
    check(reasm_complete(&r), __LINE__);
    check(guard_ok(buf, 64), __LINE__);
    free(buf);
}

static void test_full_buffer_exactly(void) {
    uint8_t *buf = alloc_buf(64);
    reasm_t r;
    reasm_init(&r, buf, 64);
    uint8_t chunk[8];
    memset(chunk, 0x11, sizeof chunk);
    check(reasm_start(&r, 64), __LINE__);
    for (int i = 0; i < 8; i++) {
        check(reasm_add(&r, chunk, 8), __LINE__);
    }
    check(reasm_complete(&r), __LINE__);
    check(guard_ok(buf, 64), __LINE__);
    free(buf);
}

static void test_announced_length_larger_than_buffer(void) {
    uint8_t *buf = alloc_buf(64);
    reasm_t r;
    reasm_init(&r, buf, 64);
    uint8_t chunk[7];
    memset(chunk, 0x22, sizeof chunk);
    check(!reasm_start(&r, 70), __LINE__); /* refuse up front */
    for (int i = 0; i < 10; i++) {
        reasm_add(&r, chunk, 7); /* a hostile sender keeps sending anyway */
    }
    check(!reasm_complete(&r), __LINE__);
    check(guard_ok(buf, 64), __LINE__);
    check(!reasm_start(&r, 0), __LINE__);
    free(buf);
}

int main(void) {
    run("well behaved sender", test_well_behaved_sender);
    run("full buffer exactly", test_full_buffer_exactly);
    run("announced length larger than buffer", test_announced_length_larger_than_buffer);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Every length that arrives over the bus is untrusted. Which length does reasm_add check
 *    against, and was that value ever checked itself?
 *
 * 2. reasm_start accepts any total_len, and reasm_add only checks against expected, never against
 *    cap.
 *
 * 3. Reject total_len > cap (or 0) in reasm_start, and in reasm_add also check n <= r->cap -
 *    r->len as defence in depth. Write the check as a subtraction so it can't overflow.
 */
