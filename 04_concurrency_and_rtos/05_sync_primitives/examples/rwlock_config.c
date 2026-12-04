/*
 * rwlock_config.c - a read-write lock guarding a table that is read often and written rarely
 *
 * A read-write lock (rwlock) lets many readers in at once, or one writer alone:
 *
 *   idle --read_lock--> readers = 1..n --last read_unlock--> idle
 *   idle --write_lock-> one writer      --write_unlock-----> idle
 *
 * It pays off when reads are frequent and long enough to matter and writes are rare: here,
 * PID gains read by every control loop and changed now and then by a parameter service.
 * For tiny critical sections a plain mutex is faster, because the rwlock's extra
 * bookkeeping costs more than the parallel reading saves.
 *
 * Standard C has no rwlock, so this program builds a simple one from a mutex, a condition
 * variable and two counters. (Exercise 04 builds a fairer one that never starves writers.)
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g rwlock_config.c -o rwlock_config && ./rwlock_config
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <threads.h>

/* ---- a simple read-write lock made from a mutex and a condition variable ---- */
typedef struct {
    mtx_t lock;    /* protects the two fields below */
    cnd_t changed; /* broadcast whenever the lock becomes free */
    unsigned readers;
    bool writer;
} rwlock_t;

static void rw_init(rwlock_t *rw) {
    mtx_init(&rw->lock, mtx_plain);
    cnd_init(&rw->changed);
    rw->readers = 0;
    rw->writer = false;
}

static void rw_read_lock(rwlock_t *rw) {
    mtx_lock(&rw->lock);
    while (rw->writer) { /* readers only wait for a writer, never for other readers */
        cnd_wait(&rw->changed, &rw->lock);
    }
    rw->readers++;
    mtx_unlock(&rw->lock);
}

static void rw_read_unlock(rwlock_t *rw) {
    mtx_lock(&rw->lock);
    rw->readers--;
    if (rw->readers == 0) {
        cnd_broadcast(&rw->changed); /* a waiting writer may go now */
    }
    mtx_unlock(&rw->lock);
}

static void rw_write_lock(rwlock_t *rw) {
    mtx_lock(&rw->lock);
    while (rw->writer || rw->readers > 0) { /* a writer must be alone */
        cnd_wait(&rw->changed, &rw->lock);
    }
    rw->writer = true;
    mtx_unlock(&rw->lock);
}

static void rw_write_unlock(rwlock_t *rw) {
    mtx_lock(&rw->lock);
    rw->writer = false;
    cnd_broadcast(&rw->changed); /* wake every waiting reader and writer */
    mtx_unlock(&rw->lock);
}

/* Non-blocking tries, used in sections 2 and 3. */
static bool rw_try_read_lock(rwlock_t *rw) {
    mtx_lock(&rw->lock);
    const bool ok = !rw->writer;
    if (ok) {
        rw->readers++;
    }
    mtx_unlock(&rw->lock);
    return ok;
}

static bool rw_try_write_lock(rwlock_t *rw) {
    mtx_lock(&rw->lock);
    const bool ok = !rw->writer && rw->readers == 0;
    if (ok) {
        rw->writer = true;
    }
    mtx_unlock(&rw->lock);
    return ok;
}

/* ---- the shared configuration ---- */
typedef struct {
    int32_t kp_milli, ki_milli, kd_milli; /* PID gains x 1000 */
    int32_t checksum;                     /* kp + ki + kd: lets a reader spot a torn copy */
} gains_t;

static rwlock_t s_lock;
static gains_t s_gains = {1000, 50, 200, 1250};

enum { READERS = 4, READS = 20000, WRITES = 500 };
static int s_torn[READERS]; /* each reader counts into its own slot: no sharing */
static int s_reader_id[READERS] = {0, 1, 2, 3};

static int control_loop(void *arg) {
    const int id = *(const int *)arg;
    for (int i = 0; i < READS; i++) {
        rw_read_lock(&s_lock); /* shared: other readers may be inside too */
        const gains_t g = s_gains;
        rw_read_unlock(&s_lock);
        if (g.kp_milli + g.ki_milli + g.kd_milli != g.checksum) {
            s_torn[id]++;
        }
    }
    return 0;
}

static int param_service(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < WRITES; i++) {
        rw_write_lock(&s_lock); /* exclusive: waits until every reader has left */
        s_gains.kp_milli = 1000 + i;
        s_gains.ki_milli = 50 + i % 7;
        s_gains.kd_milli = 200 - i % 11;
        s_gains.checksum = s_gains.kp_milli + s_gains.ki_milli + s_gains.kd_milli;
        rw_write_unlock(&s_lock);
    }
    return 0;
}

int main(void) {
    rw_init(&s_lock);

    printf("--- 1. Readers never see a half-written update ---\n");
    thrd_t r[READERS];
    thrd_t w;
    for (int i = 0; i < READERS; i++) {
        thrd_create(&r[i], control_loop, &s_reader_id[i]);
    }
    thrd_create(&w, param_service, NULL);
    for (int i = 0; i < READERS; i++) {
        thrd_join(r[i], NULL);
    }
    thrd_join(w, NULL);
    printf("torn copies seen by the 4 readers: %d %d %d %d  (the writer was always alone)\n",
           s_torn[0], s_torn[1], s_torn[2], s_torn[3]);
    printf("final kp_milli = %d  (1000 + the last of 500 updates)\n", s_gains.kp_milli);

    printf("\n--- 2. Two readers at once, but no writer while they are in ---\n");
    rw_read_lock(&s_lock);
    const bool second_reader = rw_try_read_lock(&s_lock);
    const bool writer_try = rw_try_write_lock(&s_lock);
    printf("second reader: %s  (readers share)\n", second_reader ? "got it" : "busy");
    printf("writer with readers in: %s\n", writer_try ? "got it" : "busy");
    rw_read_unlock(&s_lock);
    rw_read_unlock(&s_lock);

    printf("\n--- 3. No reader while a writer is in ---\n");
    rw_write_lock(&s_lock);
    const bool reader_try = rw_try_read_lock(&s_lock);
    printf("reader with a writer in: %s\n", reader_try ? "got it" : "busy");
    rw_write_unlock(&s_lock);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Readers never see a half-written update ---
 *   torn copies seen by the 4 readers: 0 0 0 0  (the writer was always alone)
 *   final kp_milli = 1499  (1000 + the last of 500 updates)
 *
 *   --- 2. Two readers at once, but no writer while they are in ---
 *   second reader: got it  (readers share)
 *   writer with readers in: busy
 *
 *   --- 3. No reader while a writer is in ---
 *   reader with a writer in: busy
 */
