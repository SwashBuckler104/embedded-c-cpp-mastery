/*
 * Exercise 01 - warm-up (15 min) - A counting semaphore from a mutex and a condition variable
 *
 * A semaphore is a count of permits. wait takes one, blocking while none are left; post returns
 * one. RTOS kernels provide it natively; standard C does not. Build it yourself from the two
 * primitives you already know, to see that a semaphore is just a counter with a predicate
 * loop:
 *
 *     typedef struct { mtx_t m; cnd_t available; uint32_t count; } csem_t;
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
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <threads.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    mtx_t m;
    cnd_t available;
    uint32_t count; /* permits available */
} csem_t;

/* ===================== YOUR CODE ===================== */

int csem_init(csem_t *s, uint32_t initial) {
    s->count = initial;
    if (mtx_init(&s->m, mtx_plain) != 0) {
        return -1;
    }
    if (cnd_init(&s->available) != 0) {
        mtx_destroy(&s->m);
        return -1;
    }
    return 0;
}

void csem_destroy(csem_t *s) {
    cnd_destroy(&s->available);
    mtx_destroy(&s->m);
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
    mtx_lock(&s->m);
    const uint32_t v = s->count;
    mtx_unlock(&s->m);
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

static int worker(void *arg) {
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
    return 0;
}

static void test_limits_concurrency_and_returns_every_permit(void) {
    if (!check(csem_init(&s_radio, PERMITS) == 0, __LINE__)) return;
    thrd_t t[WORKERS];
    for (int i = 0; i < WORKERS; i++) {
        thrd_create(&t[i], worker, NULL);
    }
    for (int i = 0; i < WORKERS; i++) {
        thrd_join(t[i], NULL);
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

static int poster(void *arg) {
    (void)arg;
    s_payload = 42;
    csem_post(&s_event);
    return 0;
}

static void test_wait_blocks_until_posted(void) {
    if (!check(csem_init(&s_event, 0) == 0, __LINE__)) return;
    thrd_t t;
    thrd_create(&t, poster, NULL);
    csem_wait(&s_event);
    check_eq((uintmax_t)s_payload, 42, __LINE__);
    thrd_join(t, NULL);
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
 * 1. csem_wait: lock, while (count == 0) cnd_wait(...), decrement, unlock.
 *
 * 2. csem_post increments under the lock and signals once. Why signal and not broadcast? Only one
 *    permit was added, so only one waiter can make progress.
 */
