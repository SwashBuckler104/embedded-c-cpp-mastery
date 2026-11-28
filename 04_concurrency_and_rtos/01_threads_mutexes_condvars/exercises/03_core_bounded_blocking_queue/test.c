#include "api.h"
#include "emb_test.h"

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

TEST(every_item_delivered_exactly_once) {
    REQUIRE(bq_init(&s_q) == 0);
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
    CHECK_EQ(n, total_n);
    CHECK_EQ(sum, total_n * (total_n + 1) / 2);
    bq_destroy(&s_q);
}

TEST(close_wakes_blocked_consumer_and_rejects_push) {
    REQUIRE(bq_init(&s_q) == 0);
    pthread_t c;
    s_consumed_n[0] = 0;
    pthread_create(&c, NULL, consumer, (void *)(intptr_t)0); /* blocks on an empty queue */
    CHECK(bq_push(&s_q, 5));
    bq_close(&s_q);
    pthread_join(c, NULL); /* must return, not hang */
    CHECK_EQ(s_consumed_n[0], 1);
    CHECK(!bq_push(&s_q, 6));
    bq_destroy(&s_q);
}
