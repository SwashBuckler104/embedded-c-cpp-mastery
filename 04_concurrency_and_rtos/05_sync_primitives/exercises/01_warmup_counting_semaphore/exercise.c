/*
 * Exercise 01 - warm-up (15 min) - A counting semaphore from a mutex and a condition variable
 *
 * A semaphore is a count of permits. wait takes one, blocking while none are left; post returns
 * one. RTOS kernels provide it natively, and on Linux sem_t does. Build it yourself from the
 * two primitives you already know, to see that a semaphore is just a counter with a predicate
 * loop:
 *
 *     typedef struct { pthread_mutex_t m; pthread_cond_t available; uint32_t count; } csem_t;
 *
 *     int csem_init(csem_t *s, uint32_t initial);
 *     void csem_wait(csem_t *s);      // blocks while count == 0
 *     bool csem_trywait(csem_t *s);   // never blocks
 *     void csem_post(csem_t *s);
 *     uint32_t csem_value(csem_t *s);
 *
 * The checks use it two ways: as a resource count (at most 3 of 8 workers inside at once) and as
 * a signal (initial value 0, posted by another thread). Implement the TODOs in exercise.c.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t available;
    uint32_t count; /* permits available */
} csem_t;

/* ===================== YOUR CODE ===================== */

int csem_init(csem_t *s, uint32_t initial) {
    s->count = initial;
    if (pthread_mutex_init(&s->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&s->available, NULL) != 0) {
        pthread_mutex_destroy(&s->m);
        return -1;
    }
    return 0;
}

void csem_destroy(csem_t *s) {
    pthread_cond_destroy(&s->available);
    pthread_mutex_destroy(&s->m);
}

void csem_wait(csem_t *s) {
    /* TODO */
    (void)s;
}

bool csem_trywait(csem_t *s) {
    /* TODO */
    (void)s;
    return false;
}

void csem_post(csem_t *s) {
    /* TODO */
    (void)s;
}

uint32_t csem_value(csem_t *s) {
    pthread_mutex_lock(&s->m);
    const uint32_t v = s->count;
    pthread_mutex_unlock(&s->m);
    return v;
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

static void test_trywait_takes_only_what_is_there(void) {
    csem_t s;
    if (!check(csem_init(&s, 2) == 0, __LINE__)) return;
    check(csem_trywait(&s), __LINE__);
    check(csem_trywait(&s), __LINE__);
    check(!csem_trywait(&s), __LINE__);
    check_eq((uintmax_t)csem_value(&s), 0u, __LINE__);
    csem_post(&s);
    check_eq((uintmax_t)csem_value(&s), 1u, __LINE__);
    check(csem_trywait(&s), __LINE__);
    csem_destroy(&s);
}

/* ---- at most 3 workers in the "radio" section at once ---- */
enum { PERMITS = 3, WORKERS = 8, ROUNDS = 2000 };
static csem_t s_radio;
static atomic_int s_inside, s_max_inside, s_entries;

static void *worker(void *arg) {
    (void)arg;
    for (int i = 0; i < ROUNDS; i++) {
        csem_wait(&s_radio);
        const int now = atomic_fetch_add(&s_inside, 1) + 1;
        int seen = atomic_load(&s_max_inside);
        while (now > seen && !atomic_compare_exchange_weak(&s_max_inside, &seen, now)) {
        }
        atomic_fetch_add(&s_entries, 1);
        atomic_fetch_sub(&s_inside, 1);
        csem_post(&s_radio);
    }
    return NULL;
}

static void test_limits_concurrency_and_returns_every_permit(void) {
    if (!check(csem_init(&s_radio, PERMITS) == 0, __LINE__)) return;
    pthread_t t[WORKERS];
    for (int i = 0; i < WORKERS; i++) {
        pthread_create(&t[i], NULL, worker, NULL);
    }
    for (int i = 0; i < WORKERS; i++) {
        pthread_join(t[i], NULL);
    }
    check(atomic_load(&s_max_inside) <= PERMITS, __LINE__);
    check(atomic_load(&s_max_inside) >= 1, __LINE__);
    check_eq((uintmax_t)atomic_load(&s_entries), (uintmax_t)(WORKERS * ROUNDS), __LINE__);
    check_eq((uintmax_t)csem_value(&s_radio), (uintmax_t)((unsigned)PERMITS), __LINE__);
    csem_destroy(&s_radio);
}

/* ---- signalling: initial 0, posted by another thread ---- */
static csem_t s_event;
static int s_payload;

static void *poster(void *arg) {
    (void)arg;
    s_payload = 42;
    csem_post(&s_event);
    return NULL;
}

static void test_wait_blocks_until_posted(void) {
    if (!check(csem_init(&s_event, 0) == 0, __LINE__)) return;
    pthread_t t;
    pthread_create(&t, NULL, poster, NULL);
    csem_wait(&s_event);
    check_eq((uintmax_t)s_payload, 42, __LINE__);
    pthread_join(t, NULL);
    check_eq((uintmax_t)csem_value(&s_event), 0u, __LINE__);
    csem_destroy(&s_event);
}

int main(void) {
    run("trywait takes only what is there", test_trywait_takes_only_what_is_there);
    run("limits concurrency and returns every permit",
        test_limits_concurrency_and_returns_every_permit);
    run("wait blocks until posted", test_wait_blocks_until_posted);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. csem_wait: lock, while (count == 0) pthread_cond_wait(...), decrement, unlock.
 *
 * 2. csem_post increments under the lock and signals once. Why signal and not broadcast? Only one
 *    permit was added, so only one waiter can make progress.
 */
