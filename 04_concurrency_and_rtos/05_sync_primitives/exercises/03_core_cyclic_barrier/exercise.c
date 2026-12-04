/*
 * Exercise 03 - core (30 min) - A reusable (cyclic) barrier
 *
 * Parallel per-frame work (four threads each filtering a quarter of an image, then a fusion
 * step) needs a barrier: nobody starts frame n+1 until everyone has finished frame n. Unlike a
 * latch, a barrier is reused every frame, and that's where naive versions break.
 *
 *     typedef struct {
 *         mtx_t m;
 *         cnd_t all_arrived;
 *         uint32_t parties, waiting, generation;
 *     } cbarrier_t;
 *
 *     int cbarrier_init(cbarrier_t *b, uint32_t parties);
 *     // true in exactly one thread per phase: the last to arrive
 *     bool cbarrier_wait(cbarrier_t *b);
 *
 * The return value picks a leader: one thread per phase is told it may do the per-phase step
 * (combine results, swap buffers). Implement cbarrier_wait in exercise.c.
 *
 * Follow-up: why does while (waiting != parties) wait(...) fail on the second phase?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <threads.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    mtx_t m;
    cnd_t all_arrived;
    uint32_t parties;    /* threads per phase */
    uint32_t waiting;    /* arrived in the current phase */
    /* phase number: lets waiters tell "my phase finished" from a spurious wakeup */
    uint32_t generation;
} cbarrier_t;

/* ===================== YOUR CODE ===================== */

int cbarrier_init(cbarrier_t *b, uint32_t parties) {
    if (parties == 0) {
        return -1;
    }
    b->parties = parties;
    b->waiting = 0;
    b->generation = 0;
    if (mtx_init(&b->m, mtx_plain) != 0) {
        return -1;
    }
    if (cnd_init(&b->all_arrived) != 0) {
        mtx_destroy(&b->m);
        return -1;
    }
    return 0;
}

void cbarrier_destroy(cbarrier_t *b) {
    cnd_destroy(&b->all_arrived);
    mtx_destroy(&b->m);
}

/* Blocks until `parties` threads have called it in this phase, then releases them all and
 * starts the next phase. Returns true in exactly one thread per phase (the last to arrive),
 * which can do per-phase work such as combining results. */
bool cbarrier_wait(cbarrier_t *b) {
    /* TODO */
    (void)b;
    return false;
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

enum { THREADS = 4, PHASES = 300 };

static cbarrier_t s_b;
static int s_work[THREADS][PHASES]; /* written before the barrier, read by everyone after it */
static int s_bad_reads[THREADS];
static int s_serial[PHASES];        /* only touched by the serial thread of each phase */

static int worker(void *arg) {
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
    return 0;
}

static void test_every_phase_sees_every_result_and_one_serial_thread(void) {
    if (!check(cbarrier_init(&s_b, THREADS) == 0, __LINE__)) return;
    thrd_t t[THREADS];
    for (intptr_t i = 0; i < THREADS; i++) {
        thrd_create(&t[i], worker, (void *)i);
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(t[i], NULL);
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

/*
 * HINTS (read one at a time)
 *
 * 1. The last thread to arrive resets waiting to 0, advances generation, and broadcasts.
 *
 * 2. The others remember the generation they arrived in and wait in a loop until it changes.
 *
 * 3. The last arrival must reset waiting for the next phase, so by the time a sleeping thread
 *    wakes the condition waiting == parties is false again, and it goes back to sleep forever.
 *    Worse, a fast thread may already have arrived for the next phase and incremented the count.
 *    The generation number answers the right question: "has my phase completed?"
 */
