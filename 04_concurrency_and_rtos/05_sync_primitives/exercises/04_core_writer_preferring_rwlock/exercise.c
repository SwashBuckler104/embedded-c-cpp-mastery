/*
 * Exercise 04 - core (30 min) - Writers first: a read-write lock that doesn't starve writers
 *
 * exercise.c has a working read-write lock with one problem: it prefers readers. If the 1 kHz
 * control loops on four threads keep taking read locks, there's almost never a moment with zero
 * readers, and the parameter service's write lock waits for seconds. Change the policy to
 * writer preference:
 *
 * - a writer that is waiting blocks new readers (readers already inside finish normally)
 * - the last reader out wakes one waiting writer
 * - when a writer leaves, another waiting writer goes first; if none, all waiting readers go
 *   together
 * - rw_waiting_writers reports how many writers are queued
 *
 *     typedef struct {
 *         pthread_mutex_t m;
 *         pthread_cond_t readers_ok, writer_ok;
 *         uint32_t active_readers, waiting_writers;
 *         bool writer_active;
 *     } rwlock_t;
 *
 * The full API is above.
 *
 * Follow-up: writer preference can starve readers instead. What policy avoids starving either
 * side?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t readers_ok, writer_ok;
    uint32_t active_readers;
    uint32_t waiting_writers;
    bool writer_active;
} rwlock_t;

uint32_t rw_waiting_writers(rwlock_t *l); /* for the checks and diagnostics */

/* ===================== YOUR CODE ===================== */

int rw_init(rwlock_t *l) {
    l->active_readers = 0;
    l->waiting_writers = 0;
    l->writer_active = false;
    if (pthread_mutex_init(&l->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&l->readers_ok, NULL) != 0) {
        pthread_mutex_destroy(&l->m);
        return -1;
    }
    if (pthread_cond_init(&l->writer_ok, NULL) != 0) {
        pthread_cond_destroy(&l->readers_ok);
        pthread_mutex_destroy(&l->m);
        return -1;
    }
    return 0;
}

void rw_destroy(rwlock_t *l) {
    pthread_cond_destroy(&l->writer_ok);
    pthread_cond_destroy(&l->readers_ok);
    pthread_mutex_destroy(&l->m);
}

uint32_t rw_waiting_writers(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    const uint32_t n = l->waiting_writers;
    pthread_mutex_unlock(&l->m);
    return n;
}

/* This lock works, but it prefers readers: as long as readers keep arriving, a writer never
 * gets in. TODO: make waiting writers block new readers, and count waiting writers. */

void rw_rdlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    while (l->writer_active) {
        pthread_cond_wait(&l->readers_ok, &l->m);
    }
    l->active_readers++;
    pthread_mutex_unlock(&l->m);
}

bool rw_tryrdlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    const bool ok = !l->writer_active;
    if (ok) {
        l->active_readers++;
    }
    pthread_mutex_unlock(&l->m);
    return ok;
}

void rw_rdunlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    if (--l->active_readers == 0) {
        pthread_cond_signal(&l->writer_ok);
    }
    pthread_mutex_unlock(&l->m);
}

void rw_wrlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    while (l->writer_active || l->active_readers > 0) {
        pthread_cond_wait(&l->writer_ok, &l->m);
    }
    l->writer_active = true;
    pthread_mutex_unlock(&l->m);
}

bool rw_trywrlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    const bool ok = !l->writer_active && l->active_readers == 0;
    if (ok) {
        l->writer_active = true;
    }
    pthread_mutex_unlock(&l->m);
    return ok;
}

void rw_wrunlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    l->writer_active = false;
    pthread_cond_broadcast(&l->readers_ok);
    pthread_cond_signal(&l->writer_ok);
    pthread_mutex_unlock(&l->m);
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static rwlock_t s_l;

/* Poll a condition for up to ~2 s, so a broken lock fails the check instead of hanging. */
static bool eventually_waiting_writers(uint32_t n) {
    const struct timespec nap = {0, 1000000}; /* 1 ms */
    for (int i = 0; i < 2000; i++) {
        if (rw_waiting_writers(&s_l) == n) {
            return true;
        }
        nanosleep(&nap, NULL);
    }
    return false;
}

static void test_readers_share_writers_exclude(void) {
    if (!check(rw_init(&s_l) == 0, __LINE__)) return;
    rw_rdlock(&s_l);
    check(rw_tryrdlock(&s_l), __LINE__); /* two readers at once */
    check(!rw_trywrlock(&s_l), __LINE__);
    rw_rdunlock(&s_l);
    rw_rdunlock(&s_l);
    check(rw_trywrlock(&s_l), __LINE__);
    check(!rw_tryrdlock(&s_l), __LINE__);
    check(!rw_trywrlock(&s_l), __LINE__);
    rw_wrunlock(&s_l);
    check(rw_tryrdlock(&s_l), __LINE__);
    rw_rdunlock(&s_l);
    rw_destroy(&s_l);
}

static atomic_int s_writer_done;
static void *writer(void *arg) {
    (void)arg;
    rw_wrlock(&s_l); /* blocks: a reader holds the lock */
    atomic_store(&s_writer_done, 1);
    rw_wrunlock(&s_l);
    return NULL;
}

static void test_a_waiting_writer_blocks_new_readers(void) {
    if (!check(rw_init(&s_l) == 0, __LINE__)) return;
    atomic_store(&s_writer_done, 0);
    rw_rdlock(&s_l); /* reader 1 is in */
    pthread_t w;
    pthread_create(&w, NULL, writer, NULL);
    const bool queued = eventually_waiting_writers(1);
    check(queued, __LINE__);
    if (queued) {
        /* A new reader must not overtake the waiting writer, or a steady stream of readers
         * would starve it. */
        const bool got = rw_tryrdlock(&s_l);
        check(!got, __LINE__);
        if (got) {
            rw_rdunlock(&s_l);
        }
    }
    check_eq((uintmax_t)atomic_load(&s_writer_done), 0, __LINE__);
    rw_rdunlock(&s_l); /* last reader out: the writer goes */
    pthread_join(w, NULL);
    check_eq((uintmax_t)atomic_load(&s_writer_done), 1, __LINE__);
    check_eq((uintmax_t)rw_waiting_writers(&s_l), 0u, __LINE__);
    check(rw_tryrdlock(&s_l), __LINE__); /* readers welcome again */
    rw_rdunlock(&s_l);
    rw_destroy(&s_l);
}

/* ---- stress: shared data stays consistent ---- */
enum { READERS = 4, READS = 5000, WRITERS = 2, WRITES = 2000 };
static int32_t s_a, s_b; /* invariant: a + b == 0 */
static atomic_int s_inconsistent;

static void *stress_reader(void *arg) {
    (void)arg;
    for (int i = 0; i < READS; i++) {
        rw_rdlock(&s_l);
        if (s_a + s_b != 0) {
            atomic_fetch_add(&s_inconsistent, 1);
        }
        rw_rdunlock(&s_l);
    }
    return NULL;
}
static void *stress_writer(void *arg) {
    (void)arg;
    for (int i = 0; i < WRITES; i++) {
        rw_wrlock(&s_l);
        s_a++;
        sched_yield(); /* widen the window in which the invariant is broken */
        s_b--;
        rw_wrunlock(&s_l);
    }
    return NULL;
}

static void test_stress_keeps_the_invariant(void) {
    if (!check(rw_init(&s_l) == 0, __LINE__)) return;
    pthread_t r[READERS];
    pthread_t w[WRITERS];
    for (int i = 0; i < READERS; i++) {
        pthread_create(&r[i], NULL, stress_reader, NULL);
    }
    for (int i = 0; i < WRITERS; i++) {
        pthread_create(&w[i], NULL, stress_writer, NULL);
    }
    for (int i = 0; i < READERS; i++) {
        pthread_join(r[i], NULL);
    }
    for (int i = 0; i < WRITERS; i++) {
        pthread_join(w[i], NULL);
    }
    check_eq((uintmax_t)atomic_load(&s_inconsistent), 0, __LINE__);
    check_eq((uintmax_t)s_a, (uintmax_t)(WRITERS * WRITES), __LINE__);
    rw_destroy(&s_l);
}

int main(void) {
    run("readers share writers exclude", test_readers_share_writers_exclude);
    run("a waiting writer blocks new readers", test_a_waiting_writer_blocks_new_readers);
    run("stress keeps the invariant", test_stress_keeps_the_invariant);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. rw_wrlock increments waiting_writers before it starts waiting and decrements it once it has
 *    the lock. Readers wait while writer_active || waiting_writers > 0.
 *
 * 2. rw_wrunlock: signal writer_ok if writers are waiting, otherwise broadcast readers_ok.
 *
 * 3. Alternate phases: when a writer leaves, admit all readers that were waiting at that moment (a
 *    batch), then the next writer, and so on. Serving all requests in FIFO order, with consecutive
 *    readers admitted together, also bounds every wait.
 */
