/*
 * Solution 06 - Find the bug: the SPSC queue that works on x86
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

#define Q_CAP 32u
typedef struct {
    uint64_t buf[Q_CAP];
    _Alignas(64) atomic_uint head;
    _Alignas(64) atomic_uint tail;
} queue_t;

/* ===================== SOLUTION ===================== */

void q_init(queue_t *q) {
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
}

bool q_push(queue_t *q, uint64_t v) {
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_acquire); /* slot freed */
    if (head - tail == Q_CAP) {
        return false;
    }
    q->buf[head % Q_CAP] = v;
    atomic_store_explicit(&q->head, head + 1u, memory_order_release); /* publish the data */
    return true;
}

bool q_pop(queue_t *q, uint64_t *out) {
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&q->head, memory_order_acquire); /* data visible */
    if (head == tail) {
        return false;
    }
    *out = q->buf[tail % Q_CAP];
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_release); /* done reading */
    return true;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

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

static queue_t s_q;
enum { N = 300000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint64_t v = 1; v <= N; v++) {
        while (!q_push(&s_q, v * 0x9E3779B97F4A7C15ull)) {
            sched_yield();
        }
    }
    return NULL;
}

static void test_stream_is_intact(void) {
    q_init(&s_q);
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    int bad = 0;
    for (uint64_t expect = 1; expect <= N;) {
        uint64_t v;
        if (q_pop(&s_q, &v)) {
            bad += (v != expect * 0x9E3779B97F4A7C15ull);
            expect++;
        }
    }
    pthread_join(t, NULL);
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("stream is intact", test_stream_is_intact);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
