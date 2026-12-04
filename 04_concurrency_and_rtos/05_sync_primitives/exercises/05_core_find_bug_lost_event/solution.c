/*
 * Solution 05 - Find the bug: the completion event that gets lost
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

/* An auto-reset event: event_set() wakes one waiter, or is remembered until the next wait if
 * nobody is waiting yet. Several sets before a wait collapse into one (like a binary semaphore). */
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t cv;
    bool signalled;
} event_t;

/* ===================== SOLUTION ===================== */

int event_init(event_t *e) {
    e->signalled = false;
    if (pthread_mutex_init(&e->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&e->cv, NULL) != 0) {
        pthread_mutex_destroy(&e->m);
        return -1;
    }
    return 0;
}

void event_destroy(event_t *e) {
    pthread_cond_destroy(&e->cv);
    pthread_mutex_destroy(&e->m);
}

static struct timespec deadline_after(uint32_t ms) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_sec += (time_t)(ms / 1000u);
    t.tv_nsec += (long)(ms % 1000u) * 1000000L;
    if (t.tv_nsec >= 1000000000L) {
        t.tv_sec++;
        t.tv_nsec -= 1000000000L;
    }
    return t;
}

/* Bug 1 fixed: a condition variable has no memory. The state (signalled) is what's remembered;
 * the signal only wakes whoever is already waiting for that state to change. */
void event_set(event_t *e) {
    pthread_mutex_lock(&e->m);
    e->signalled = true;
    pthread_mutex_unlock(&e->m);
    pthread_cond_signal(&e->cv);
}

/* Waits until the event is set or `timeout_ms` passes. Returns true (and clears the event) if it
 * was set, false on timeout. */
bool event_wait_for(event_t *e, uint32_t timeout_ms) {
    const struct timespec deadline = deadline_after(timeout_ms);
    pthread_mutex_lock(&e->m);
    /* Bug 2 fixed: wait in a loop on the predicate. A wakeup without the state set (spurious,
     * or another waiter consumed it first) goes back to waiting until the deadline. */
    int rc = 0;
    while (!e->signalled && rc != ETIMEDOUT) {
        rc = pthread_cond_timedwait(&e->cv, &e->m, &deadline);
    }
    const bool got = e->signalled;
    e->signalled = false; /* auto-reset: consume it */
    pthread_mutex_unlock(&e->m);
    return got;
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

static void test_set_before_wait_is_not_lost(void) {
    event_t e;
    if (!check(event_init(&e) == 0, __LINE__)) return;
    event_set(&e); /* the DMA finished before the task got around to waiting */
    check(event_wait_for(&e, 200), __LINE__);
    check(!event_wait_for(&e, 20), __LINE__); /* consumed: auto-reset */
    event_destroy(&e);
}

static void test_sets_collapse_into_one(void) {
    event_t e;
    if (!check(event_init(&e) == 0, __LINE__)) return;
    event_set(&e);
    event_set(&e);
    check(event_wait_for(&e, 200), __LINE__);
    check(!event_wait_for(&e, 20), __LINE__);
    event_destroy(&e);
}

static void test_timeout_without_a_set(void) {
    event_t e;
    if (!check(event_init(&e) == 0, __LINE__)) return;
    check(!event_wait_for(&e, 30), __LINE__);
    event_destroy(&e);
}

/* ---- two threads: an "ISR" sets 200 times, each time waiting for an acknowledgement ---- */
enum { ROUNDS = 200 };
static event_t s_req, s_ack;
static atomic_int s_missed, s_stop;

static void *responder(void *arg) {
    (void)arg;
    for (int i = 0; i < ROUNDS && !atomic_load(&s_stop); i++) {
        if (!event_wait_for(&s_req, 500)) {
            atomic_fetch_add(&s_missed, 1);
        }
        event_set(&s_ack); /* may run before the other side waits for it */
    }
    return NULL;
}

static void test_ping_pong_never_misses(void) {
    if (!check(event_init(&s_req) == 0, __LINE__)) return;
    if (!check(event_init(&s_ack) == 0, __LINE__)) return;
    pthread_t t;
    pthread_create(&t, NULL, responder, NULL);
    int missed_acks = 0;
    for (int i = 0; i < ROUNDS && missed_acks < 3; i++) {
        event_set(&s_req);
        if (!event_wait_for(&s_ack, 500)) {
            missed_acks++;
        }
    }
    atomic_store(&s_stop, 1); /* a broken event: let the responder give up quickly */
    pthread_join(t, NULL);
    check_eq((uintmax_t)missed_acks, 0, __LINE__);
    check_eq((uintmax_t)atomic_load(&s_missed), 0, __LINE__);
    event_destroy(&s_req);
    event_destroy(&s_ack);
}

int main(void) {
    run("set before wait is not lost", test_set_before_wait_is_not_lost);
    run("sets collapse into one", test_sets_collapse_into_one);
    run("timeout without a set", test_timeout_without_a_set);
    run("ping pong never misses", test_ping_pong_never_misses);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
