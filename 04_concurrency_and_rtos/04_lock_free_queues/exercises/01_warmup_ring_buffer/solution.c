/*
 * Solution 01 - A ring buffer with free-running indices
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

_Static_assert((RB_CAP & (RB_CAP - 1u)) == 0u, "RB_CAP must be a power of two");

void rb_init(ringbuf_t *r) {
    r->head = 0;
    r->tail = 0;
}

bool rb_push(ringbuf_t *r, uint8_t v) {
    if (r->head - r->tail == RB_CAP) {
        return false;
    }
    r->buf[r->head & (RB_CAP - 1u)] = v;
    r->head++;
    return true;
}

bool rb_pop(ringbuf_t *r, uint8_t *out) {
    if (r->head == r->tail) {
        return false;
    }
    *out = r->buf[r->tail & (RB_CAP - 1u)];
    r->tail++;
    return true;
}

bool rb_peek(const ringbuf_t *r, uint8_t *out) {
    if (r->head == r->tail) {
        return false;
    }
    *out = r->buf[r->tail & (RB_CAP - 1u)];
    return true;
}

size_t rb_count(const ringbuf_t *r) { return (size_t)(r->head - r->tail); }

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
