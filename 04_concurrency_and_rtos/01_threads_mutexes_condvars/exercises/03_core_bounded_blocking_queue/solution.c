/*
 * Solution 03 - A bounded blocking queue with condition variables
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <threads.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define BQ_CAP 8
typedef struct {
    mtx_t m;
    cnd_t not_empty, not_full;
    int32_t buf[BQ_CAP];
    size_t head, count;
    bool closed;
} bqueue_t;

/* ===================== SOLUTION ===================== */

int bq_init(bqueue_t *q) {
    q->head = 0;
    q->count = 0;
    q->closed = false;
    if (mtx_init(&q->m, mtx_plain) != 0) {
        return -1;
    }
    if (cnd_init(&q->not_empty) != 0 || cnd_init(&q->not_full) != 0) {
        return -1;
    }
    return 0;
}

void bq_destroy(bqueue_t *q) {
    cnd_destroy(&q->not_full);
    cnd_destroy(&q->not_empty);
    mtx_destroy(&q->m);
}

bool bq_push(bqueue_t *q, int32_t v) {
    mtx_lock(&q->m);
    while (q->count == BQ_CAP && !q->closed) {
        cnd_wait(&q->not_full, &q->m);
    }
    if (q->closed) {
        mtx_unlock(&q->m);
        return false;
    }
    q->buf[(q->head + q->count) % BQ_CAP] = v;
    q->count++;
    cnd_signal(&q->not_empty);
    mtx_unlock(&q->m);
    return true;
}

bool bq_pop(bqueue_t *q, int32_t *out) {
    mtx_lock(&q->m);
    while (q->count == 0 && !q->closed) {
        cnd_wait(&q->not_empty, &q->m);
    }
    if (q->count == 0) { /* closed and drained */
        mtx_unlock(&q->m);
        return false;
    }
    *out = q->buf[q->head];
    q->head = (q->head + 1u) % BQ_CAP;
    q->count--;
    cnd_signal(&q->not_full);
    mtx_unlock(&q->m);
    return true;
}

void bq_close(bqueue_t *q) {
    mtx_lock(&q->m);
    q->closed = true;
    cnd_broadcast(&q->not_empty); /* wake ALL waiters, both sides */
    cnd_broadcast(&q->not_full);
    mtx_unlock(&q->m);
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

enum { PRODUCERS = 3, CONSUMERS = 2, PER_PRODUCER = 20000 };
static bqueue_t s_q;
static int64_t s_consumed_sum[CONSUMERS];
static int64_t s_consumed_n[CONSUMERS];

static int producer(void *arg) {
    const int32_t base = (int32_t)(intptr_t)arg * PER_PRODUCER;
    for (int32_t i = 1; i <= PER_PRODUCER; i++) {
        if (!bq_push(&s_q, base + i)) {
            break;
        }
    }
    return 0;
}

static int consumer(void *arg) {
    const intptr_t id = (intptr_t)arg;
    int32_t v;
    while (bq_pop(&s_q, &v)) {
        s_consumed_sum[id] += v;
        s_consumed_n[id]++;
    }
    return 0;
}

static void test_every_item_delivered_exactly_once(void) {
    if (!check(bq_init(&s_q) == 0, __LINE__)) return;
    thrd_t p[PRODUCERS];
    thrd_t c[CONSUMERS];
    for (intptr_t i = 0; i < CONSUMERS; i++) {
        thrd_create(&c[i], consumer, (void *)i);
    }
    for (intptr_t i = 0; i < PRODUCERS; i++) {
        thrd_create(&p[i], producer, (void *)i);
    }
    for (int i = 0; i < PRODUCERS; i++) {
        thrd_join(p[i], NULL);
    }
    bq_close(&s_q); /* consumers drain what is left, then exit */
    int64_t sum = 0;
    int64_t n = 0;
    for (int i = 0; i < CONSUMERS; i++) {
        thrd_join(c[i], NULL);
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
    thrd_t c;
    s_consumed_n[0] = 0;
    thrd_create(&c, consumer, (void *)(intptr_t)0); /* blocks on an empty queue */
    check(bq_push(&s_q, 5), __LINE__);
    bq_close(&s_q);
    thrd_join(c, NULL); /* must return, not hang */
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
