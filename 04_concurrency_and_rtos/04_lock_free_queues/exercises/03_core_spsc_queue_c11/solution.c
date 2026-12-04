/*
 * Solution 03 - A lock-free SPSC queue: ISR to task
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#define SPSC_CAP 64u
typedef struct {
    uint32_t buf[SPSC_CAP];
    _Alignas(64) atomic_uint head;
    _Alignas(64) atomic_uint tail;
} spsc_t;

/* ===================== SOLUTION ===================== */

_Static_assert((SPSC_CAP & (SPSC_CAP - 1u)) == 0u, "SPSC_CAP must be a power of two");

void spsc_init(spsc_t *q) {
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
}

bool spsc_push(spsc_t *q, uint32_t v) {
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed); /* our own */
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_acquire); /* consumer's */
    if (head - tail == SPSC_CAP) {
        return false;
    }
    q->buf[head & (SPSC_CAP - 1u)] = v;
    atomic_store_explicit(&q->head, head + 1u, memory_order_release); /* publish the slot */
    return true;
}

bool spsc_pop(spsc_t *q, uint32_t *out) {
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&q->head, memory_order_acquire);
    if (head == tail) {
        return false;
    }
    *out = q->buf[tail & (SPSC_CAP - 1u)];
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_release); /* free the slot */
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

/* An unimplemented queue makes the producer spin forever: fail, don't hang. */
__attribute__((constructor)) static void arm_watchdog(void) { alarm(30); }

static spsc_t s_q;
enum { N = 500000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint32_t v = 1; v <= N; v++) {
        while (!spsc_push(&s_q, v)) {
            sched_yield();
        }
    }
    return NULL;
}

static void test_single_threaded_capacity(void) {
    spsc_init(&s_q);
    for (uint32_t i = 0; i < SPSC_CAP; i++) {
        check(spsc_push(&s_q, i), __LINE__);
    }
    check(!spsc_push(&s_q, 999), __LINE__);
    uint32_t v;
    check(spsc_pop(&s_q, &v) && v == 0, __LINE__);
    check(spsc_push(&s_q, 999), __LINE__);
}

static void test_concurrent_in_order_no_loss(void) {
    spsc_init(&s_q);
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    uint32_t expect = 1;
    int bad = 0;
    uint64_t spins = 0;
    while (expect <= N && spins < 2000000000u) {
        uint32_t v;
        if (spsc_pop(&s_q, &v)) {
            bad += (v != expect);
            expect++;
        } else {
            spins++;
        }
    }
    pthread_join(t, NULL);
    check_eq((uintmax_t)expect, (uintmax_t)(N + 1u), __LINE__);
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("single threaded capacity", test_single_threaded_capacity);
    run("concurrent in order no loss", test_concurrent_in_order_no_loss);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
