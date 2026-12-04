/*
 * Exercise 01 - warm-up (15 min) - A one-job mailbox between the CPU and an accelerator
 *
 * The simplest CPU-accelerator interface: one job slot and one status word. The CPU writes the
 * arguments, then the status; the device reads the status, then the arguments; the result comes
 * back the same way. Getting the order of those accesses right is the whole exercise.
 *
 *      EMPTY --cpu_submit--> SUBMITTED --dev_take--> RUNNING --dev_complete--> DONE
 *        ^                                                                        |
 *        +------------------------------- cpu_collect ----------------------------+
 *
 *     typedef struct { uint32_t arg[4]; uint32_t result; atomic_uint state; } mailbox_t;
 *     bool cpu_submit(mailbox_t *m, const uint32_t arg[4]);
 *     bool cpu_collect(mailbox_t *m, uint32_t *result);
 *     bool dev_take(mailbox_t *m, uint32_t arg[4]);
 *     void dev_complete(mailbox_t *m, uint32_t result);
 *
 * Implement them in exercise.c with explicit memory orders. The checks run the device as a
 * thread; ThreadSanitizer checks that arg and result (plain fields) are properly ordered by the
 * state transitions.
 *
 * Follow-up: on real hardware the device isn't a thread, and the mailbox lives in memory shared
 * over a bus. What replaces the release store in cpu_submit, and what replaces the acquire load
 * in cpu_collect?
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

/* A one-job mailbox between the CPU and an accelerator.
 *
 *   EMPTY ──cpu_submit──► SUBMITTED ──dev_take──► RUNNING ──dev_complete──► DONE
 *   ──cpu_collect──► EMPTY
 *
 * Each transition is made by one side only, so a single atomic state field is enough. The job
 * fields are plain data: the state's release/acquire pairs order them. */
enum { MB_EMPTY, MB_SUBMITTED, MB_RUNNING, MB_DONE };

typedef struct {
    uint32_t arg[4];  /* written by the CPU before submitting */
    uint32_t result;  /* written by the device before completing */
    atomic_uint state;
} mailbox_t;

/* CPU side */
bool cpu_submit(mailbox_t *m, const uint32_t arg[4]); /* false unless EMPTY */
bool cpu_collect(mailbox_t *m, uint32_t *result);     /* false unless DONE; then EMPTY again */
/* device side */
bool dev_take(mailbox_t *m, uint32_t arg[4]);         /* false unless SUBMITTED; then RUNNING */
void dev_complete(mailbox_t *m, uint32_t result);     /* RUNNING -> DONE */

/* ===================== YOUR CODE ===================== */

void mb_init(mailbox_t *m) { atomic_init(&m->state, MB_EMPTY); }

bool cpu_submit(mailbox_t *m, const uint32_t arg[4]) {
    /* TODO */
    (void)m;
    (void)arg;
    return false;
}

bool cpu_collect(mailbox_t *m, uint32_t *result) {
    /* TODO */
    (void)m;
    (void)result;
    return false;
}

bool dev_take(mailbox_t *m, uint32_t arg[4]) {
    /* TODO */
    (void)m;
    (void)arg;
    return false;
}

void dev_complete(mailbox_t *m, uint32_t result) {
    /* TODO */
    (void)m;
    (void)result;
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

static void test_state_machine_single_threaded(void) {
    mailbox_t m;
    mb_init(&m);
    const uint32_t a[4] = {1, 2, 3, 4};
    uint32_t got[4] = {0, 0, 0, 0};
    uint32_t r = 0;
    check(!cpu_collect(&m, &r), __LINE__);
    check(!dev_take(&m, got), __LINE__);
    if (!check(cpu_submit(&m, a), __LINE__)) return;
    check(!cpu_submit(&m, a), __LINE__); /* busy */
    if (!check(dev_take(&m, got), __LINE__)) return;
    check_eq((uintmax_t)got[3], 4u, __LINE__);
    check_eq((uintmax_t)atomic_load(&m.state), (uintmax_t)((unsigned)MB_RUNNING), __LINE__);
    check(!cpu_collect(&m, &r), __LINE__); /* not done yet */
    dev_complete(&m, 99);
    if (!check(cpu_collect(&m, &r), __LINE__)) return;
    check_eq((uintmax_t)r, 99u, __LINE__);
    check_eq((uintmax_t)atomic_load(&m.state), (uintmax_t)((unsigned)MB_EMPTY), __LINE__);
}

/* ---- the device as a thread: sums its four arguments ---- */
enum { JOBS = 20000 };
static mailbox_t s_m;
static atomic_bool s_stop;

static void *device(void *arg) {
    (void)arg;
    uint32_t a[4];
    while (!atomic_load(&s_stop)) {
        if (dev_take(&s_m, a)) {
            dev_complete(&s_m, a[0] + a[1] + a[2] + a[3]);
        } else {
            sched_yield();
        }
    }
    return NULL;
}

static void test_many_jobs_through_one_mailbox(void) {
    mb_init(&s_m);
    pthread_t dev;
    pthread_create(&dev, NULL, device, NULL);
    unsigned wrong = 0, done = 0;
    for (uint32_t j = 0; j < JOBS; j++) {
        const uint32_t a[4] = {j, j * 2u, j * 3u, 7u};
        unsigned spins = 0;
        while (!cpu_submit(&s_m, a) && ++spins < 2000000u) {
            sched_yield();
        }
        uint32_t r = 0;
        spins = 0;
        while (!cpu_collect(&s_m, &r) && ++spins < 2000000u) {
            sched_yield();
        }
        if (spins >= 2000000u) {
            break; /* a broken mailbox: fail instead of hanging */
        }
        if (r != j * 6u + 7u) {
            wrong++;
        }
        done++;
    }
    atomic_store(&s_stop, true);
    pthread_join(dev, NULL);
    check_eq((uintmax_t)done, (uintmax_t)((unsigned)JOBS), __LINE__);
    check_eq((uintmax_t)wrong, 0u, __LINE__);
}

int main(void) {
    run("state machine single threaded", test_state_machine_single_threaded);
    run("many jobs through one mailbox", test_many_jobs_through_one_mailbox);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Data first, then the state with memory_order_release. Read the state with
 *    memory_order_acquire before touching the data.
 *
 * 2. Each transition is made by exactly one side, so no compare-and-swap is needed.
 *
 * 3. Before the status write: a DMB (or DSB if the status write is to a device register that must
 *    complete), plus a cache clean of the argument lines if the shared memory is cacheable and the
 *    device isn't coherent. After reading a DONE status: a DMB before reading the result, plus a
 *    cache invalidate of the result lines on a non-coherent system. See 03/08 Caches and 03/09
 *    Barriers.
 */
