#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>

#include "api.h"
#include "emb_test.h"

enum { CONSUMERS = 6, ROUNDS = 300 };
static atomic_int s_destroyed;
static int s_saw_all_writes;

static void on_destroy(shared_buf_t *b) {
    atomic_fetch_add(&s_destroyed, 1);
    int all = 1;
    for (int i = 0; i < CONSUMERS; i++) {
        all &= (b->data[i] == 0xAB); /* plain reads of every consumer's plain write */
    }
    s_saw_all_writes = all;
}

static shared_buf_t s_buf;

static void *consumer(void *arg) {
    const int id = (int)(intptr_t)arg;
    s_buf.data[id] = 0xAB; /* plain write, published by our release */
    sb_release(&s_buf);
    return NULL;
}

TEST(last_release_destroys_exactly_once_and_sees_all_writes) {
    for (int round = 0; round < ROUNDS; round++) {
        atomic_store(&s_destroyed, 0);
        s_saw_all_writes = 0;
        sb_init(&s_buf, on_destroy);
        for (int i = 0; i < CONSUMERS; i++) {
            s_buf.data[i] = 0;
            sb_retain(&s_buf); /* the producer hands one reference to each consumer */
        }
        pthread_t t[CONSUMERS];
        for (intptr_t i = 0; i < CONSUMERS; i++) {
            pthread_create(&t[i], NULL, consumer, (void *)i);
        }
        sb_release(&s_buf); /* the producer drops its own reference */
        for (int i = 0; i < CONSUMERS; i++) {
            pthread_join(t[i], NULL);
        }
        if (atomic_load(&s_destroyed) != 1 || !s_saw_all_writes) {
            CHECK_EQ(atomic_load(&s_destroyed), 1);
            CHECK(s_saw_all_writes);
            return;
        }
    }
}
