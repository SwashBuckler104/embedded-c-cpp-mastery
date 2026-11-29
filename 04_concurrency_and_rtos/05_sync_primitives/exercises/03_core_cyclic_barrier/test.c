#include "api.h"
#include "emb_test.h"

enum { THREADS = 4, PHASES = 300 };

static cbarrier_t s_b;
static int s_work[THREADS][PHASES]; /* written before the barrier, read by everyone after it */
static int s_bad_reads[THREADS];
static int s_serial[PHASES];        /* only touched by the serial thread of each phase */

static void *worker(void *arg) {
    const intptr_t id = (intptr_t)arg;
    for (int ph = 0; ph < PHASES; ph++) {
        s_work[id][ph] = ph * 100 + (int)id + 1;
        const bool serial = cbarrier_wait(&s_b);
        /* After the barrier, every thread's phase-ph result must be there. */
        for (int other = 0; other < THREADS; other++) {
            if (s_work[other][ph] != ph * 100 + other + 1) {
                s_bad_reads[id]++;
            }
        }
        if (serial) {
            s_serial[ph]++;
        }
        /* A second barrier keeps the serial counts phase-separated and exercises reuse. */
        cbarrier_wait(&s_b);
    }
    return NULL;
}

TEST(every_phase_sees_every_result_and_one_serial_thread) {
    REQUIRE(cbarrier_init(&s_b, THREADS) == 0);
    pthread_t t[THREADS];
    for (intptr_t i = 0; i < THREADS; i++) {
        pthread_create(&t[i], NULL, worker, (void *)i);
    }
    for (int i = 0; i < THREADS; i++) {
        pthread_join(t[i], NULL);
    }
    int bad = 0;
    for (int i = 0; i < THREADS; i++) {
        bad += s_bad_reads[i];
    }
    CHECK_EQ(bad, 0);
    int serial_ok = 0;
    for (int ph = 0; ph < PHASES; ph++) {
        serial_ok += s_serial[ph] == 1 ? 1 : 0;
    }
    CHECK_EQ(serial_ok, PHASES);
    CHECK_EQ(s_b.generation, 2u * PHASES);
    CHECK_EQ(s_b.waiting, 0u);
    cbarrier_destroy(&s_b);
}

TEST(single_party_never_blocks) {
    cbarrier_t b;
    REQUIRE(cbarrier_init(&b, 1) == 0);
    CHECK(cbarrier_wait(&b));
    CHECK(cbarrier_wait(&b));
    CHECK_EQ(b.generation, 2u);
    cbarrier_destroy(&b);
    CHECK(cbarrier_init(&b, 0) != 0);
}
