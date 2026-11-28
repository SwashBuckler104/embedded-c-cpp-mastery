#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

#include "api.h"
#include "emb_test.h"

static spinlock_t s_lock;
static uint64_t s_plain_counter; /* NOT atomic: only the spinlock protects it */

static void *worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 50000; i++) {
        spin_lock(&s_lock);
        s_plain_counter++;
        spin_unlock(&s_lock);
    }
    return NULL;
}

TEST(mutual_exclusion_and_visibility) {
    spin_init(&s_lock);
    pthread_t t[4];
    for (int i = 0; i < 4; i++) {
        pthread_create(&t[i], NULL, worker, NULL);
    }
    for (int i = 0; i < 4; i++) {
        pthread_join(t[i], NULL);
    }
    CHECK_EQ(s_plain_counter, 200000u);
}

TEST(trylock_semantics) {
    spin_init(&s_lock);
    CHECK(spin_trylock(&s_lock));
    CHECK(!spin_trylock(&s_lock)); /* already held */
    spin_unlock(&s_lock);
    CHECK(spin_trylock(&s_lock));
    spin_unlock(&s_lock);
}
