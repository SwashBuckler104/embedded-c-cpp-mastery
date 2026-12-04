/*
 * Solution 03 - A reusable (cyclic) barrier
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t all_arrived;
    uint32_t parties;    /* threads per phase */
    uint32_t waiting;    /* arrived in the current phase */
    /* phase number: lets waiters tell "my phase finished" from a spurious wakeup */
    uint32_t generation;
} cbarrier_t;

/* ===================== SOLUTION ===================== */

int cbarrier_init(cbarrier_t *b, uint32_t parties) {
    if (parties == 0) {
        return -1;
    }
    b->parties = parties;
    b->waiting = 0;
    b->generation = 0;
    if (pthread_mutex_init(&b->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&b->all_arrived, NULL) != 0) {
        pthread_mutex_destroy(&b->m);
        return -1;
    }
    return 0;
}

void cbarrier_destroy(cbarrier_t *b) {
    pthread_cond_destroy(&b->all_arrived);
    pthread_mutex_destroy(&b->m);
}

/* Blocks until `parties` threads have called it in this phase, then releases them all and
 * starts the next phase. Returns true in exactly one thread per phase (the last to arrive),
 * which can do per-phase work such as combining results. */
bool cbarrier_wait(cbarrier_t *b) {
    pthread_mutex_lock(&b->m);
    const uint32_t my_generation = b->generation;
    if (++b->waiting == b->parties) {
        /* Last to arrive: reset for the next phase BEFORE releasing anyone, so a fast thread
         * that comes straight back counts toward the new phase. */
        b->waiting = 0;
        b->generation++;
        pthread_mutex_unlock(&b->m);
        pthread_cond_broadcast(&b->all_arrived);
        return true;
    }
    /* Wait for the generation to change, not for "waiting == parties": by the time a slow
     * waiter wakes, the count may already belong to the next phase. */
    while (b->generation == my_generation) {
        pthread_cond_wait(&b->all_arrived, &b->m);
    }
    pthread_mutex_unlock(&b->m);
    return false;
}

/* ============ CHECKS (same as exercise.c) ============ */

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

static void test_every_phase_sees_every_result_and_one_serial_thread(void) {
    if (!check(cbarrier_init(&s_b, THREADS) == 0, __LINE__)) return;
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
    check_eq((uintmax_t)bad, 0, __LINE__);
    int serial_ok = 0;
    for (int ph = 0; ph < PHASES; ph++) {
        serial_ok += s_serial[ph] == 1 ? 1 : 0;
    }
    check_eq((uintmax_t)serial_ok, (uintmax_t)PHASES, __LINE__);
    check_eq((uintmax_t)s_b.generation, (uintmax_t)(2u * PHASES), __LINE__);
    check_eq((uintmax_t)s_b.waiting, 0u, __LINE__);
    cbarrier_destroy(&s_b);
}

static void test_single_party_never_blocks(void) {
    cbarrier_t b;
    if (!check(cbarrier_init(&b, 1) == 0, __LINE__)) return;
    check(cbarrier_wait(&b), __LINE__);
    check(cbarrier_wait(&b), __LINE__);
    check_eq((uintmax_t)b.generation, 2u, __LINE__);
    cbarrier_destroy(&b);
    check(cbarrier_init(&b, 0) != 0, __LINE__);
}

int main(void) {
    run("every phase sees every result and one serial thread",
        test_every_phase_sees_every_result_and_one_serial_thread);
    run("single party never blocks", test_single_party_never_blocks);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
