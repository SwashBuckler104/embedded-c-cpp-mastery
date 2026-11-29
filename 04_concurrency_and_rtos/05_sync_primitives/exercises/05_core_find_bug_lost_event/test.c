#define _POSIX_C_SOURCE 200809L
#include <stdatomic.h>
#include <time.h>

#include "api.h"
#include "emb_test.h"

TEST(set_before_wait_is_not_lost) {
    event_t e;
    REQUIRE(event_init(&e) == 0);
    event_set(&e); /* the DMA finished before the task got around to waiting */
    CHECK(event_wait_for(&e, 200));
    CHECK(!event_wait_for(&e, 20)); /* consumed: auto-reset */
    event_destroy(&e);
}

TEST(sets_collapse_into_one) {
    event_t e;
    REQUIRE(event_init(&e) == 0);
    event_set(&e);
    event_set(&e);
    CHECK(event_wait_for(&e, 200));
    CHECK(!event_wait_for(&e, 20));
    event_destroy(&e);
}

TEST(timeout_without_a_set) {
    event_t e;
    REQUIRE(event_init(&e) == 0);
    CHECK(!event_wait_for(&e, 30));
    event_destroy(&e);
}

/* ---- two threads: an "ISR" sets 200 times, each time waiting for an acknowledgement ---- */
enum { ROUNDS = 200 };
static event_t s_req, s_ack;
static atomic_int s_missed, s_stop;

static void *responder(void *arg) {
    (void)arg;
    for (int i = 0; i < ROUNDS && !atomic_load(&s_stop); i++) {
        if (!event_wait_for(&s_req, 500)) {
            atomic_fetch_add(&s_missed, 1);
        }
        event_set(&s_ack); /* may run before the other side waits for it */
    }
    return NULL;
}

TEST(ping_pong_never_misses) {
    REQUIRE(event_init(&s_req) == 0);
    REQUIRE(event_init(&s_ack) == 0);
    pthread_t t;
    pthread_create(&t, NULL, responder, NULL);
    int missed_acks = 0;
    for (int i = 0; i < ROUNDS && missed_acks < 3; i++) {
        event_set(&s_req);
        if (!event_wait_for(&s_ack, 500)) {
            missed_acks++;
        }
    }
    atomic_store(&s_stop, 1); /* a broken event: let the responder give up quickly */
    pthread_join(t, NULL);
    CHECK_EQ(missed_acks, 0);
    CHECK_EQ(atomic_load(&s_missed), 0);
    event_destroy(&s_req);
    event_destroy(&s_ack);
}
