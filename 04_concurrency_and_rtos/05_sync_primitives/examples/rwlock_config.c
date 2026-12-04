/*
 * rwlock_config.c - a read-write lock guarding a table that is read often and written rarely
 *
 * A read-write lock (rwlock) lets many readers in at once, or one writer alone:
 *
 *   idle --rdlock--> readers = 1..n --last unlock--> idle
 *   idle --wrlock--> one writer      --unlock------> idle
 *
 * It pays off when reads are frequent and long enough to matter and writes are rare: here,
 * PID gains read by every control loop and changed now and then by a parameter service.
 * For tiny critical sections a plain mutex is faster, because the rwlock's extra
 * bookkeeping costs more than the parallel reading saves.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread rwlock_config.c -o rwlock_config && ./rwlock_config
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    int32_t kp_milli, ki_milli, kd_milli; /* PID gains x 1000 */
    int32_t checksum;                     /* kp + ki + kd: lets a reader spot a torn copy */
} gains_t;

static pthread_rwlock_t s_lock = PTHREAD_RWLOCK_INITIALIZER;
static gains_t s_gains = {1000, 50, 200, 1250};

enum { READERS = 4, READS = 20000, WRITES = 500 };
static int s_torn[READERS]; /* each reader counts into its own slot: no sharing */

static void *control_loop(void *arg) {
    const intptr_t id = (intptr_t)arg;
    for (int i = 0; i < READS; i++) {
        pthread_rwlock_rdlock(&s_lock); /* shared: other readers may be inside too */
        const gains_t g = s_gains;
        pthread_rwlock_unlock(&s_lock);
        if (g.kp_milli + g.ki_milli + g.kd_milli != g.checksum) {
            s_torn[id]++;
        }
    }
    return NULL;
}

static void *param_service(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < WRITES; i++) {
        pthread_rwlock_wrlock(&s_lock); /* exclusive: waits until every reader has left */
        s_gains.kp_milli = 1000 + i;
        s_gains.ki_milli = 50 + i % 7;
        s_gains.kd_milli = 200 - i % 11;
        s_gains.checksum = s_gains.kp_milli + s_gains.ki_milli + s_gains.kd_milli;
        pthread_rwlock_unlock(&s_lock);
    }
    return NULL;
}

int main(void) {
    printf("--- 1. Readers never see a half-written update ---\n");
    pthread_t r[READERS];
    pthread_t w;
    for (intptr_t i = 0; i < READERS; i++) {
        pthread_create(&r[i], NULL, control_loop, (void *)i);
    }
    pthread_create(&w, NULL, param_service, NULL);
    for (int i = 0; i < READERS; i++) {
        pthread_join(r[i], NULL);
    }
    pthread_join(w, NULL);
    printf("torn copies seen by the 4 readers: %d %d %d %d  (the writer was always alone)\n",
           s_torn[0], s_torn[1], s_torn[2], s_torn[3]);
    printf("final kp_milli = %d  (1000 + the last of 500 updates)\n", s_gains.kp_milli);

    printf("\n--- 2. Two readers at once, but no writer while they are in ---\n");
    pthread_rwlock_rdlock(&s_lock);
    const int second_reader = pthread_rwlock_tryrdlock(&s_lock);
    const int writer_try = pthread_rwlock_trywrlock(&s_lock);
    printf("second tryrdlock: %s  (readers share)\n", second_reader == 0 ? "got it" : "busy");
    printf("trywrlock with readers in: %s  (EBUSY)\n", writer_try == 0 ? "got it" : "busy");
    pthread_rwlock_unlock(&s_lock);
    pthread_rwlock_unlock(&s_lock);

    printf("\n--- 3. No reader while a writer is in ---\n");
    pthread_rwlock_wrlock(&s_lock);
    const int reader_try = pthread_rwlock_tryrdlock(&s_lock);
    printf("tryrdlock with a writer in: %s\n", reader_try == 0 ? "got it" : "busy");
    pthread_rwlock_unlock(&s_lock);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Readers never see a half-written update ---
 *   torn copies seen by the 4 readers: 0 0 0 0  (the writer was always alone)
 *   final kp_milli = 1499  (1000 + the last of 500 updates)
 *
 *   --- 2. Two readers at once, but no writer while they are in ---
 *   second tryrdlock: got it  (readers share)
 *   trywrlock with readers in: busy  (EBUSY)
 *
 *   --- 3. No reader while a writer is in ---
 *   tryrdlock with a writer in: busy
 */
