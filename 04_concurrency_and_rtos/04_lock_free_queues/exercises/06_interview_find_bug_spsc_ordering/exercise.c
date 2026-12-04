/*
 * Exercise 06 - interview (15-20 min) - Find the bug: the SPSC queue that works on x86
 *
 * A colleague's SPSC queue passes every test on their x86 laptop. On the dual-core target, the
 * consumer occasionally reads a slot before the producer's data lands, and TSan reports a data
 * race on the buffer. The code in exercise.c uses atomics, so what's wrong?
 *
 * Fix it with the minimum change. Run it with --preset tsan.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

void q_init(queue_t *q) {
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
}

bool q_push(queue_t *q, uint64_t v) {
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    if (head - tail == Q_CAP) {
        return false;
    }
    q->buf[head % Q_CAP] = v;
    atomic_store_explicit(&q->head, head + 1u, memory_order_relaxed);
    return true;
}

bool q_pop(queue_t *q, uint64_t *out) {
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed);
    if (head == tail) {
        return false;
    }
    *out = q->buf[tail % Q_CAP];
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_relaxed);
    return true;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Look at the memory order on each index store and on each load of the other side's index.
 *
 * 2. relaxed makes the index update atomic, but lets the CPU and compiler make it visible before
 *    the slot write it was supposed to publish.
 *
 * 3. Publishing stores need release, and the loads that observe them need acquire. Each side's
 *    load of its own index can stay relaxed.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does it work on x86 anyway? (x86-TSO doesn't reorder stores with stores, or loads with
 *     loads, in hardware. Only the compiler could break it, and at -O0 it doesn't.)
 *   - What does the fixed version cost on x86? On ARMv8? (x86: nothing extra. ARMv8: STLR/LDAR
 *     instead of STR/LDR.)
 */
