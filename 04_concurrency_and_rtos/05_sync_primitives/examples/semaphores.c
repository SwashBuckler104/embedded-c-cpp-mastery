/*
 * Semaphores: a counter of available "permits" with an atomic wait-and-take.
 *
 *   sem_wait:  while (count == 0) sleep;  count--;      (P, take, down)
 *   sem_post:  count++;  wake one waiter                (V, give, up)
 *
 * Two different jobs, same object:
 *
 *   counting, initial = N        binary used for signalling, initial = 0
 *   ┌──────────────┐             producer/ISR ──post──► [0|1] ──wait──► consumer
 *   │ N resources  │             "an event happened"; whoever posts need not be
 *   │ (DMA chans)  │             the one who waits: no ownership, unlike a mutex
 *   └──────────────┘
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdint.h>

#include "emb_test.h"

/* ---- counting: 2 DMA channels shared by 6 workers ---- */
enum { CHANNELS = 2, WORKERS = 6, JOBS = 200 };
static sem_t s_channels;
static atomic_int s_in_use, s_max_in_use;

static void *worker(void *arg) {
    (void)arg;
    for (int j = 0; j < JOBS; j++) {
        sem_wait(&s_channels); /* take a permit: blocks while both channels are busy */
        const int now = atomic_fetch_add(&s_in_use, 1) + 1;
        int seen = atomic_load(&s_max_in_use);
        while (now > seen && !atomic_compare_exchange_weak(&s_max_in_use, &seen, now)) {
        }
        atomic_fetch_sub(&s_in_use, 1);
        sem_post(&s_channels); /* give it back */
    }
    return NULL;
}

TEST(counting_semaphore_limits_concurrency) {
    REQUIRE(sem_init(&s_channels, 0, CHANNELS) == 0);
    pthread_t t[WORKERS];
    for (int i = 0; i < WORKERS; i++) {
        pthread_create(&t[i], NULL, worker, NULL);
    }
    for (int i = 0; i < WORKERS; i++) {
        pthread_join(t[i], NULL);
    }
    CHECK(atomic_load(&s_max_in_use) <= CHANNELS);
    int value = -1;
    sem_getvalue(&s_channels, &value);
    CHECK_EQ(value, CHANNELS); /* every permit returned */
    sem_destroy(&s_channels);
}

/* ---- signalling: a "frame ready" event from one thread to another ---- */
static sem_t s_frame_ready;
static int32_t s_frame[4]; /* plain data: the semaphore orders it (post happens-before wait) */

static void *camera(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < 4; i++) {
        s_frame[i] = 100 + i;
    }
    sem_post(&s_frame_ready);
    return NULL;
}

TEST(binary_semaphore_signals_an_event) {
    REQUIRE(sem_init(&s_frame_ready, 0, 0) == 0); /* starts "not happened" */
    pthread_t t;
    pthread_create(&t, NULL, camera, NULL);
    sem_wait(&s_frame_ready); /* posted by ANOTHER thread: fine for a semaphore */
    CHECK_EQ(s_frame[3], 103);
    pthread_join(t, NULL);

    /* A post with nobody waiting is remembered, unlike a condition variable signal. */
    sem_post(&s_frame_ready);
    CHECK_EQ(sem_trywait(&s_frame_ready), 0);
    CHECK_EQ(sem_trywait(&s_frame_ready), -1); /* EAGAIN: no permit left */
    sem_destroy(&s_frame_ready);
}
