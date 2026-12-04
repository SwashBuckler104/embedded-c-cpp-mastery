/*
 * Exercise 01 - warm-up (15 min) - A ring buffer with free-running indices
 *
 * The single-threaded ring buffer every firmware engineer writes: UART receive buffers, log
 * FIFOs, sample queues. Use the free-running index design: head and tail only ever increase
 * (and wrap naturally at 2^32). The slot is index & (CAP - 1), and the fill level is head -
 * tail. With a power-of-two capacity, all 16 slots are usable and full and empty are
 * unambiguous.
 *
 *      CAP = 8, after 11 pushes and 6 pops:  head = 11, tail = 6, count = 5
 *      slots: [ 8 9 10 _ _ _ 6 7 ]   head & 7 = 3 (next write), tail & 7 = 6 (next read)
 *
 *     #define RB_CAP 16u   // power of two
 *     typedef struct { uint8_t buf[RB_CAP]; uint32_t head, tail; } ringbuf_t;
 *     void   rb_init(ringbuf_t *r);
 *     bool   rb_push(ringbuf_t *r, uint8_t v);     // false if full
 *     bool   rb_pop(ringbuf_t *r, uint8_t *out);   // false if empty
 *     bool   rb_peek(const ringbuf_t *r, uint8_t *out);
 *     size_t rb_count(const ringbuf_t *r);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define RB_CAP 16u
typedef struct {
    uint8_t buf[RB_CAP];
    uint32_t head, tail;
} ringbuf_t;

/* ===================== YOUR CODE ===================== */

void rb_init(ringbuf_t *r) {
    r->head = 0;
    r->tail = 0;
}

bool rb_push(ringbuf_t *r, uint8_t v) {
    (void)r;
    (void)v;
    return false; /* TODO */
}

bool rb_pop(ringbuf_t *r, uint8_t *out) {
    (void)r;
    (void)out;
    return false; /* TODO */
}

bool rb_peek(const ringbuf_t *r, uint8_t *out) {
    (void)r;
    (void)out;
    return false; /* TODO */
}

size_t rb_count(const ringbuf_t *r) {
    (void)r;
    return 0; /* TODO */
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

static void test_fill_drain_all_slots(void) {
    ringbuf_t r;
    rb_init(&r);
    uint8_t v = 0;
    check(!rb_pop(&r, &v), __LINE__);
    for (unsigned i = 0; i < RB_CAP; i++) {
        check(rb_push(&r, (uint8_t)i), __LINE__);
    }
    check(!rb_push(&r, 99), __LINE__); /* all 16 slots usable, then full */
    check_eq((uintmax_t)rb_count(&r), (uintmax_t)RB_CAP, __LINE__);
    check(rb_peek(&r, &v) && v == 0, __LINE__);
    for (unsigned i = 0; i < RB_CAP; i++) {
        check(rb_pop(&r, &v) && v == (uint8_t)i, __LINE__);
    }
    check_eq((uintmax_t)rb_count(&r), 0, __LINE__);
}

static void test_index_overflow_is_harmless(void) {
    ringbuf_t r;
    rb_init(&r);
    r.head = r.tail = 0xFFFFFFF8u;
    for (unsigned round = 0; round < 3; round++) {
        for (unsigned i = 0; i < 10; i++) {
            check(rb_push(&r, (uint8_t)(i + round)), __LINE__);
        }
        check_eq((uintmax_t)rb_count(&r), 10, __LINE__);
        uint8_t v;
        for (unsigned i = 0; i < 10; i++) {
            check(rb_pop(&r, &v) && v == (uint8_t)(i + round), __LINE__);
        }
    }
}

int main(void) {
    run("fill drain all slots", test_fill_drain_all_slots);
    run("index overflow is harmless", test_index_overflow_is_harmless);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Full is head - tail == RB_CAP, and empty is head == tail. Unsigned subtraction is correct
 *    even after head wraps past UINT32_MAX.
 *
 * 2. Write at buf[head & (RB_CAP - 1)], then head++.
 *
 * 3. The alternative design, which wraps indices at CAP and keeps one slot always empty, wastes a
 *    slot. Interviewers often ask you to compare the two.
 */
