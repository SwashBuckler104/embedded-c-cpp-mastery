/*
 * Exercise 03 - core (30-40 min) - A bounded blocking queue with condition variables
 *
 * The producer-consumer queue between a sensor-reading thread and a processing thread, on
 * embedded Linux (Jetson, Raspberry Pi) or any POSIX RTOS. Producers block while it's full, and
 * consumers block while it's empty. close lets everyone shut down cleanly.
 *
 *     #define BQ_CAP 8
 *     typedef struct {
 *         pthread_mutex_t m;
 *         pthread_cond_t not_empty, not_full;
 *         int32_t buf[BQ_CAP];
 *         size_t head, count;
 *         bool closed;
 *     } bqueue_t;
 *
 *     int  bq_init(bqueue_t *q);                 // 0 on success
 *     void bq_destroy(bqueue_t *q);
 *     bool bq_push(bqueue_t *q, int32_t v);      // blocks while full; false once closed
 *     // blocks while empty; false when closed AND drained
 *     bool bq_pop(bqueue_t *q, int32_t *out);
 *     void bq_close(bqueue_t *q);                // wakes every waiter
 *
 * RULES
 *   - while (!predicate) pthread_cond_wait(...). Never use if: spurious wakeups are allowed, and
 *     another thread may consume the item first.
 *   - After close, consumers still drain the remaining items before bq_pop returns false.
 *   - TSan-clean. Run with --preset tsan.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define BQ_CAP 8
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t not_empty, not_full;
    int32_t buf[BQ_CAP];
    size_t head, count;
    bool closed;
} bqueue_t;

/* ===================== YOUR CODE ===================== */

int bq_init(bqueue_t *q) {
    q->head = 0;
    q->count = 0;
    q->closed = false;
    if (pthread_mutex_init(&q->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&q->not_empty, NULL) != 0 || pthread_cond_init(&q->not_full, NULL) != 0) {
        return -1;
    }
    return 0;
}

void bq_destroy(bqueue_t *q) {
    pthread_cond_destroy(&q->not_full);
    pthread_cond_destroy(&q->not_empty);
    pthread_mutex_destroy(&q->m);
}

bool bq_push(bqueue_t *q, int32_t v) {
    (void)q;
    (void)v;
    return false; /* TODO */
}

bool bq_pop(bqueue_t *q, int32_t *out) {
    (void)q;
    (void)out;
    return false; /* TODO */
}

void bq_close(bqueue_t *q) { (void)q; /* TODO */ }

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

enum { PRODUCERS = 3, CONSUMERS = 2, PER_PRODUCER = 20000 };
static bqueue_t s_q;
static int64_t s_consumed_sum[CONSUMERS];
static int64_t s_consumed_n[CONSUMERS];

static void *producer(void *arg) {
    const int32_t base = (int32_t)(intptr_t)arg * PER_PRODUCER;
    for (int32_t i = 1; i <= PER_PRODUCER; i++) {
        if (!bq_push(&s_q, base + i)) {
            break;
        }
    }
    return NULL;
}

static void *consumer(void *arg) {
    const intptr_t id = (intptr_t)arg;
    int32_t v;
    while (bq_pop(&s_q, &v)) {
        s_consumed_sum[id] += v;
        s_consumed_n[id]++;
    }
    return NULL;
}

static void test_every_item_delivered_exactly_once(void) {
    if (!check(bq_init(&s_q) == 0, __LINE__)) return;
    pthread_t p[PRODUCERS];
    pthread_t c[CONSUMERS];
    for (intptr_t i = 0; i < CONSUMERS; i++) {
        pthread_create(&c[i], NULL, consumer, (void *)i);
    }
    for (intptr_t i = 0; i < PRODUCERS; i++) {
        pthread_create(&p[i], NULL, producer, (void *)i);
    }
    for (int i = 0; i < PRODUCERS; i++) {
        pthread_join(p[i], NULL);
    }
    bq_close(&s_q); /* consumers drain what is left, then exit */
    int64_t sum = 0;
    int64_t n = 0;
    for (int i = 0; i < CONSUMERS; i++) {
        pthread_join(c[i], NULL);
        sum += s_consumed_sum[i];
        n += s_consumed_n[i];
    }
    const int64_t total_n = (int64_t)PRODUCERS * PER_PRODUCER;
    check_eq((uintmax_t)n, (uintmax_t)total_n, __LINE__);
    check_eq((uintmax_t)sum, (uintmax_t)(total_n * (total_n + 1) / 2), __LINE__);
    bq_destroy(&s_q);
}

static void test_close_wakes_blocked_consumer_and_rejects_push(void) {
    if (!check(bq_init(&s_q) == 0, __LINE__)) return;
    pthread_t c;
    s_consumed_n[0] = 0;
    pthread_create(&c, NULL, consumer, (void *)(intptr_t)0); /* blocks on an empty queue */
    check(bq_push(&s_q, 5), __LINE__);
    bq_close(&s_q);
    pthread_join(c, NULL); /* must return, not hang */
    check_eq((uintmax_t)s_consumed_n[0], 1, __LINE__);
    check(!bq_push(&s_q, 6), __LINE__);
    bq_destroy(&s_q);
}

int main(void) {
    run("every item delivered exactly once", test_every_item_delivered_exactly_once);
    run("close wakes blocked consumer and rejects push",
        test_close_wakes_blocked_consumer_and_rejects_push);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Push waits on not_full while count == BQ_CAP && !closed, writes at (head + count) % BQ_CAP,
 *    then signals not_empty.
 *
 * 2. Pop waits on not_empty while count == 0 && !closed. If count == 0 after the wait, the queue
 *    is closed and drained: return false.
 *
 * 3. close sets the flag under the lock and broadcasts both condition variables. Signal would wake
 *    only one waiter, and the others would sleep forever.
 *
 * FOLLOW-UP QUESTIONS
 *   - Signal inside or outside the critical section? (Both are correct. Outside can avoid waking
 *     a thread only for it to block on the mutex. Inside is simpler to reason about.)
 *   - What changes in an ISR -> task version? (The ISR can't block or take a mutex: use a
 *     lock-free SPSC ring, see 04_lock_free_queues, or an RTOS queue with FromISR.)
 */
