#include <stdatomic.h>

#include "api.h"
#include "emb_test.h"

TEST(trywait_takes_only_what_is_there) {
    csem_t s;
    REQUIRE(csem_init(&s, 2) == 0);
    CHECK(csem_trywait(&s));
    CHECK(csem_trywait(&s));
    CHECK(!csem_trywait(&s));
    CHECK_EQ(csem_value(&s), 0u);
    csem_post(&s);
    CHECK_EQ(csem_value(&s), 1u);
    CHECK(csem_trywait(&s));
    csem_destroy(&s);
}

/* ---- at most 3 workers in the "radio" section at once ---- */
enum { PERMITS = 3, WORKERS = 8, ROUNDS = 2000 };
static csem_t s_radio;
static atomic_int s_inside, s_max_inside, s_entries;

static void *worker(void *arg) {
    (void)arg;
    for (int i = 0; i < ROUNDS; i++) {
        csem_wait(&s_radio);
        const int now = atomic_fetch_add(&s_inside, 1) + 1;
        int seen = atomic_load(&s_max_inside);
        while (now > seen && !atomic_compare_exchange_weak(&s_max_inside, &seen, now)) {
        }
        atomic_fetch_add(&s_entries, 1);
        atomic_fetch_sub(&s_inside, 1);
        csem_post(&s_radio);
    }
    return NULL;
}

TEST(limits_concurrency_and_returns_every_permit) {
    REQUIRE(csem_init(&s_radio, PERMITS) == 0);
    pthread_t t[WORKERS];
    for (int i = 0; i < WORKERS; i++) {
        pthread_create(&t[i], NULL, worker, NULL);
    }
    for (int i = 0; i < WORKERS; i++) {
        pthread_join(t[i], NULL);
    }
    CHECK(atomic_load(&s_max_inside) <= PERMITS);
    CHECK(atomic_load(&s_max_inside) >= 1);
    CHECK_EQ(atomic_load(&s_entries), WORKERS * ROUNDS);
    CHECK_EQ(csem_value(&s_radio), (unsigned)PERMITS);
    csem_destroy(&s_radio);
}

/* ---- signalling: initial 0, posted by another thread ---- */
static csem_t s_event;
static int s_payload;

static void *poster(void *arg) {
    (void)arg;
    s_payload = 42;
    csem_post(&s_event);
    return NULL;
}

TEST(wait_blocks_until_posted) {
    REQUIRE(csem_init(&s_event, 0) == 0);
    pthread_t t;
    pthread_create(&t, NULL, poster, NULL);
    csem_wait(&s_event);
    CHECK_EQ(s_payload, 42);
    pthread_join(t, NULL);
    CHECK_EQ(csem_value(&s_event), 0u);
    csem_destroy(&s_event);
}
