#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>

#include "api.h"
#include "emb_test.h"

/* The true extremes are recorded exactly ONCE per round, in the middle of a
 * storm of ordinary values from other threads. A non-atomic
 * check-then-store can overwrite them with a smaller value, and since
 * nothing larger arrives later, the loss is permanent and visible. */
enum { HAMMERS = 3, PER_THREAD = 4000, ROUNDS = 200 };
static extremes_t s_e;
static atomic_int s_go;

static void *hammer(void *arg) {
    (void)arg;
    while (!atomic_load(&s_go)) {
    }
    for (int32_t i = 0; i < PER_THREAD; i++) {
        extremes_record(&s_e, i % 1000);
        extremes_record(&s_e, -(i % 1000));
    }
    return NULL;
}

TEST(rare_extremes_are_never_lost) {
    int lost = 0;
    for (int round = 0; round < ROUNDS && lost == 0; round++) {
        extremes_init(&s_e);
        atomic_store(&s_go, 0);
        pthread_t t[HAMMERS];
        for (int i = 0; i < HAMMERS; i++) {
            pthread_create(&t[i], NULL, hammer, NULL);
        }
        atomic_store(&s_go, 1);
        extremes_record(&s_e, 1000000);  /* the one true maximum */
        extremes_record(&s_e, -1000000); /* the one true minimum */
        for (int i = 0; i < HAMMERS; i++) {
            pthread_join(t[i], NULL);
        }
        lost += (atomic_load(&s_e.max) != 1000000) + (atomic_load(&s_e.min) != -1000000);
    }
    CHECK_EQ(lost, 0);
}

TEST(single_values) {
    extremes_init(&s_e);
    extremes_record(&s_e, 7);
    CHECK_EQ(atomic_load(&s_e.max), 7);
    CHECK_EQ(atomic_load(&s_e.min), 7);
}
