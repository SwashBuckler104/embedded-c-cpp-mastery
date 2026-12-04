/*
 * semaphores.c - a semaphore is a counter of permits with a wait-and-take operation
 *
 *   sem_wait:  while (count == 0) sleep;  count--     (also called take, P, down)
 *   sem_post:  count++;  wake one waiter               (also called give, V, up)
 *
 * The same object does two different jobs:
 *
 *   counting, starts at N           signalling, starts at 0
 *   +-------------------+           producer --post--> [count] --wait--> consumer
 *   | N resources       |           "it happened". The thread that posts need not be
 *   | (DMA channels)    |           the one that waits: a semaphore has no owner,
 *   +-------------------+           unlike a mutex.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread semaphores.c -o semaphores && ./semaphores
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

/* ---- counting: 2 DMA channels shared by 6 workers ---- */
enum { CHANNELS = 2, WORKERS = 6, JOBS = 200 };
static sem_t s_channels;
static atomic_int s_in_use;
static atomic_int s_max_in_use;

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

/* ---- signalling: "frame ready" from one thread to another ---- */
static sem_t s_frame_ready;
static int32_t s_frame[4]; /* plain data: everything before the post is visible after wait */

static void *camera(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < 4; i++) {
        s_frame[i] = 100 + i;
    }
    sem_post(&s_frame_ready);
    return NULL;
}

int main(void) {
    printf("--- 1. A counting semaphore limits how many use a resource ---\n");
    sem_init(&s_channels, 0, CHANNELS);
    pthread_t t[WORKERS];
    for (int i = 0; i < WORKERS; i++) {
        pthread_create(&t[i], NULL, worker, NULL);
    }
    for (int i = 0; i < WORKERS; i++) {
        pthread_join(t[i], NULL);
    }
    const int max_in_use = atomic_load(&s_max_in_use);
    printf("most channels in use at once: at most %d? %s\n", CHANNELS,
           max_in_use <= CHANNELS ? "yes" : "NO");
    int value = -1;
    sem_getvalue(&s_channels, &value);
    printf("permits left = %d  (every worker gave its permit back)\n", value);
    sem_destroy(&s_channels);

    printf("\n--- 2. A semaphore starting at 0 signals an event ---\n");
    sem_init(&s_frame_ready, 0, 0); /* 0: "has not happened yet" */
    pthread_t cam;
    pthread_create(&cam, NULL, camera, NULL);
    sem_wait(&s_frame_ready); /* posted by ANOTHER thread: fine for a semaphore */
    printf("s_frame[3] = %d  (written before the post, so visible after the wait)\n",
           s_frame[3]);
    pthread_join(cam, NULL);

    printf("\n--- 3. A post with nobody waiting is remembered ---\n");
    sem_post(&s_frame_ready);
    const int first = sem_trywait(&s_frame_ready);
    const int second = sem_trywait(&s_frame_ready);
    const int err = errno;
    printf("first trywait = %d  (the earlier post was counted; a condvar would forget it)\n",
           first);
    printf("second trywait = %d, errno %s  (no permit left)\n", second,
           err == EAGAIN ? "EAGAIN" : "other");
    sem_destroy(&s_frame_ready);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A counting semaphore limits how many use a resource ---
 *   most channels in use at once: at most 2? yes
 *   permits left = 2  (every worker gave its permit back)
 *
 *   --- 2. A semaphore starting at 0 signals an event ---
 *   s_frame[3] = 103  (written before the post, so visible after the wait)
 *
 *   --- 3. A post with nobody waiting is remembered ---
 *   first trywait = 0  (the earlier post was counted; a condvar would forget it)
 *   second trywait = -1, errno EAGAIN  (no permit left)
 */
