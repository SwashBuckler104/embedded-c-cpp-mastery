/*
 * A read-write lock: many readers at once, or one writer alone.
 *
 *   state:  idle ──rdlock──► readers=1..n ──last rdunlock──► idle
 *           idle ──wrlock──► writer ─────────wrunlock──────► idle
 *
 * Worth it when reads are frequent, long enough to matter, and writes rare: a
 * configuration or calibration table read by every control loop and updated
 * by a parameter service. For tiny critical sections a plain mutex is
 * faster, because an rwlock's bookkeeping costs more than it saves.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    int32_t kp_milli, ki_milli, kd_milli; /* PID gains x1000 */
    int32_t checksum;                     /* kp + ki + kd: readers verify consistency */
} gains_t;

static pthread_rwlock_t s_lock = PTHREAD_RWLOCK_INITIALIZER;
static gains_t s_gains = {1000, 50, 200, 1250};

enum { READERS = 4, READS = 20000, WRITES = 500 };
static int s_torn[READERS];

static void *control_loop(void *arg) {
    const intptr_t id = (intptr_t)arg;
    for (int i = 0; i < READS; i++) {
        pthread_rwlock_rdlock(&s_lock); /* shared: other readers may be here too */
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
        pthread_rwlock_wrlock(&s_lock); /* exclusive: waits for readers to leave */
        s_gains.kp_milli = 1000 + i;
        s_gains.ki_milli = 50 + i % 7;
        s_gains.kd_milli = 200 - i % 11;
        s_gains.checksum = s_gains.kp_milli + s_gains.ki_milli + s_gains.kd_milli;
        pthread_rwlock_unlock(&s_lock);
    }
    return NULL;
}

TEST(readers_never_see_a_half_written_update) {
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
    for (int i = 0; i < READERS; i++) {
        CHECK_EQ(s_torn[i], 0);
    }
    CHECK_EQ(s_gains.kp_milli, 1000 + WRITES - 1);
}

TEST(two_readers_hold_it_at_once_a_writer_cannot) {
    REQUIRE(pthread_rwlock_rdlock(&s_lock) == 0);
    CHECK_EQ(pthread_rwlock_tryrdlock(&s_lock), 0); /* a second read lock: allowed */
    CHECK(pthread_rwlock_trywrlock(&s_lock) != 0);  /* EBUSY while readers are in */
    pthread_rwlock_unlock(&s_lock);
    pthread_rwlock_unlock(&s_lock);
    CHECK_EQ(pthread_rwlock_trywrlock(&s_lock), 0);
    CHECK(pthread_rwlock_tryrdlock(&s_lock) != 0); /* and none while a writer is */
    pthread_rwlock_unlock(&s_lock);
}
