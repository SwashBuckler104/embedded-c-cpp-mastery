/*
 * semaphores.c - a semaphore is a counter of permits with a wait-and-take operation
 *
 *   wait:  while (count == 0) sleep;  count--     (also called take, P, down)
 *   post:  count++;  wake one waiter               (also called give, V, up)
 *
 * The same object does two different jobs:
 *
 *   counting, starts at N           signalling, starts at 0
 *   +-------------------+           producer --post--> [count] --wait--> consumer
 *   | N resources       |           "it happened". The thread that posts need not be
 *   | (DMA channels)    |           the one that waits: a semaphore has no owner,
 *   +-------------------+           unlike a mutex.
 *
 * Standard C has no semaphore type, so this program builds one from a mutex, a condition
 * variable and a counter. That is all a semaphore is inside. (An RTOS gives you one ready
 * made: xSemaphoreCreateCounting in FreeRTOS, topic 07.)
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g semaphores.c -o semaphores && ./semaphores
 */
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <threads.h>

/* ---- a counting semaphore made from a mutex and a condition variable ---- */
typedef struct {
    mtx_t lock;
    cnd_t changed; /* signalled whenever count goes up */
    unsigned count;
} semaphore_t;

static void semaphore_init(semaphore_t *s, unsigned initial) {
    mtx_init(&s->lock, mtx_plain);
    cnd_init(&s->changed);
    s->count = initial;
}

static void semaphore_destroy(semaphore_t *s) {
    cnd_destroy(&s->changed);
    mtx_destroy(&s->lock);
}

static void semaphore_wait(semaphore_t *s) {
    mtx_lock(&s->lock);
    while (s->count == 0) {
        cnd_wait(&s->changed, &s->lock); /* no permit: sleep until a post */
    }
    s->count--;
    mtx_unlock(&s->lock);
}

static bool semaphore_trywait(semaphore_t *s) {
    mtx_lock(&s->lock);
    const bool got = s->count > 0;
    if (got) {
        s->count--;
    }
    mtx_unlock(&s->lock);
    return got;
}

static void semaphore_post(semaphore_t *s) {
    mtx_lock(&s->lock);
    s->count++;
    cnd_signal(&s->changed); /* wake one waiter, if any */
    mtx_unlock(&s->lock);
}

static unsigned semaphore_value(semaphore_t *s) {
    mtx_lock(&s->lock);
    const unsigned v = s->count;
    mtx_unlock(&s->lock);
    return v;
}

/* ---- counting: 2 DMA channels shared by 6 workers ---- */
enum { CHANNELS = 2, WORKERS = 6, JOBS = 200 };
static semaphore_t s_channels;
static atomic_int s_in_use;
static atomic_int s_max_in_use;

static int worker(void *arg) {
    (void)arg;
    for (int j = 0; j < JOBS; j++) {
        semaphore_wait(&s_channels); /* take a permit: blocks while both channels are busy */
        const int now = atomic_fetch_add(&s_in_use, 1) + 1;
        int seen = atomic_load(&s_max_in_use);
        while (now > seen && !atomic_compare_exchange_weak(&s_max_in_use, &seen, now)) {
        }
        atomic_fetch_sub(&s_in_use, 1);
        semaphore_post(&s_channels); /* give it back */
    }
    return 0;
}

/* ---- signalling: "frame ready" from one thread to another ---- */
static semaphore_t s_frame_ready;
static int32_t s_frame[4]; /* plain data: everything before the post is visible after wait */

static int camera(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < 4; i++) {
        s_frame[i] = 100 + i;
    }
    semaphore_post(&s_frame_ready);
    return 0;
}

int main(void) {
    printf("--- 1. A counting semaphore limits how many use a resource ---\n");
    semaphore_init(&s_channels, CHANNELS);
    thrd_t t[WORKERS];
    for (int i = 0; i < WORKERS; i++) {
        thrd_create(&t[i], worker, NULL);
    }
    for (int i = 0; i < WORKERS; i++) {
        thrd_join(t[i], NULL);
    }
    const int max_in_use = atomic_load(&s_max_in_use);
    printf("most channels in use at once: at most %d? %s\n", CHANNELS,
           max_in_use <= CHANNELS ? "yes" : "NO");
    printf("permits left = %u  (every worker gave its permit back)\n",
           semaphore_value(&s_channels));
    semaphore_destroy(&s_channels);

    printf("\n--- 2. A semaphore starting at 0 signals an event ---\n");
    semaphore_init(&s_frame_ready, 0); /* 0: "has not happened yet" */
    thrd_t cam;
    thrd_create(&cam, camera, NULL);
    semaphore_wait(&s_frame_ready); /* posted by ANOTHER thread: fine for a semaphore */
    printf("s_frame[3] = %d  (written before the post, so visible after the wait)\n",
           s_frame[3]);
    thrd_join(cam, NULL);

    printf("\n--- 3. A post with nobody waiting is remembered ---\n");
    semaphore_post(&s_frame_ready);
    const bool first = semaphore_trywait(&s_frame_ready);
    const bool second = semaphore_trywait(&s_frame_ready);
    printf("first trywait: %s  (the earlier post was counted; a condvar would forget it)\n",
           first ? "got a permit" : "nothing");
    printf("second trywait: %s  (no permit left)\n", second ? "got a permit" : "nothing");
    semaphore_destroy(&s_frame_ready);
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
 *   first trywait: got a permit  (the earlier post was counted; a condvar would forget it)
 *   second trywait: nothing  (no permit left)
 */
