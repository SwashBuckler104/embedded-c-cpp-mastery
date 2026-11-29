#define _POSIX_C_SOURCE 200809L
#include <sched.h>
#include <stdatomic.h>
#include <time.h>

#include "api.h"
#include "emb_test.h"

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

TEST(readers_share_writers_exclude) {
    REQUIRE(rw_init(&s_l) == 0);
    rw_rdlock(&s_l);
    CHECK(rw_tryrdlock(&s_l)); /* two readers at once */
    CHECK(!rw_trywrlock(&s_l));
    rw_rdunlock(&s_l);
    rw_rdunlock(&s_l);
    CHECK(rw_trywrlock(&s_l));
    CHECK(!rw_tryrdlock(&s_l));
    CHECK(!rw_trywrlock(&s_l));
    rw_wrunlock(&s_l);
    CHECK(rw_tryrdlock(&s_l));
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

TEST(a_waiting_writer_blocks_new_readers) {
    REQUIRE(rw_init(&s_l) == 0);
    atomic_store(&s_writer_done, 0);
    rw_rdlock(&s_l); /* reader 1 is in */
    pthread_t w;
    pthread_create(&w, NULL, writer, NULL);
    const bool queued = eventually_waiting_writers(1);
    CHECK(queued);
    if (queued) {
        /* A new reader must not overtake the waiting writer, or a steady stream of readers
         * would starve it. */
        const bool got = rw_tryrdlock(&s_l);
        CHECK(!got);
        if (got) {
            rw_rdunlock(&s_l);
        }
    }
    CHECK_EQ(atomic_load(&s_writer_done), 0);
    rw_rdunlock(&s_l); /* last reader out: the writer goes */
    pthread_join(w, NULL);
    CHECK_EQ(atomic_load(&s_writer_done), 1);
    CHECK_EQ(rw_waiting_writers(&s_l), 0u);
    CHECK(rw_tryrdlock(&s_l)); /* readers welcome again */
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

TEST(stress_keeps_the_invariant) {
    REQUIRE(rw_init(&s_l) == 0);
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
    CHECK_EQ(atomic_load(&s_inconsistent), 0);
    CHECK_EQ(s_a, WRITERS * WRITES);
    rw_destroy(&s_l);
}
