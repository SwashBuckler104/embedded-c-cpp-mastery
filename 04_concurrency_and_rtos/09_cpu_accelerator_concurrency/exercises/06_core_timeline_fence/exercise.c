/*
 * Exercise 06 - core (25 min) - A timeline fence that survives wraparound
 *
 * Instead of a done-flag per job, number the jobs and let the device publish the number of the
 * last one it finished. "Is job 41 done?" becomes one atomic load and a comparison, and any
 * number of waiters can ask about any job. GPU and accelerator APIs call this a timeline
 * semaphore, a fence value or a sync point.
 *
 * The catch is the comparison. A 32-bit counter at 1000 jobs per second wraps in about 50 days,
 * well within a robot's uptime, and completed >= fence is wrong at the wrap.
 *
 *      fences:   ... 0xFFFFFFFE  0xFFFFFFFF  0x00000000  0x00000001 ...
 *      completed = 0x00000000:  is 0xFFFFFFFF done?   0 >= 0xFFFFFFFF  -> "no"   (wrong)
 *                               distance 0 - 0xFFFFFFFF = 1 (mod 2^32), "positive" -> "yes"
 *
 * Implement them in exercise.c. The threaded check starts just before the wrap.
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

/* A timeline: the CPU numbers jobs with a 32-bit counter that wraps; the device reports the last
 * job number it completed (jobs complete in order). Valid while fewer than 2^31 jobs are
 * outstanding. */
typedef struct {
    uint32_t submitted;    /* CPU only: last fence value handed out */
    atomic_uint completed; /* device: last fence value completed */
} timeline_t;

/* ===================== YOUR CODE ===================== */

void tl_init(timeline_t *t, uint32_t start) {
    t->submitted = start;
    atomic_init(&t->completed, start);
}

uint32_t tl_next(timeline_t *t) {
    /* TODO */
    (void)t;
    return 0;
}

void tl_signal(timeline_t *t, uint32_t fence) {
    /* TODO */
    (void)t;
    (void)fence;
}

bool tl_signaled(timeline_t *t, uint32_t fence) {
    /* TODO */
    (void)t;
    (void)fence;
    return false;
}

uint32_t tl_pending(timeline_t *t) {
    /* TODO */
    (void)t;
    return 0;
}

bool tl_wait(timeline_t *t, uint32_t fence, uint32_t max_yields) {
    /* TODO */
    (void)t;
    (void)fence;
    (void)max_yields;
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

static void test_basic_ordering(void) {
    timeline_t t;
    tl_init(&t, 0);
    const uint32_t a = tl_next(&t), b = tl_next(&t);
    check_eq((uintmax_t)a, 1u, __LINE__);
    check_eq((uintmax_t)b, 2u, __LINE__);
    check_eq((uintmax_t)tl_pending(&t), 2u, __LINE__);
    check(tl_signaled(&t, 0), __LINE__); /* the start value counts as done */
    check(!tl_signaled(&t, a), __LINE__);
    tl_signal(&t, a);
    check(tl_signaled(&t, a), __LINE__);
    check(!tl_signaled(&t, b), __LINE__);
    check_eq((uintmax_t)tl_pending(&t), 1u, __LINE__);
    tl_signal(&t, b);
    check(tl_signaled(&t, a), __LINE__); /* earlier fences stay signalled */
    check(tl_wait(&t, b, 0), __LINE__);
}

static void test_across_the_wrap(void) {
    timeline_t t;
    tl_init(&t, 0xFFFFFFFEu);
    const uint32_t f1 = tl_next(&t), f2 = tl_next(&t), f3 = tl_next(&t);
    check_eq((uintmax_t)f1, 0xFFFFFFFFu, __LINE__);
    check_eq((uintmax_t)f2, 0u, __LINE__);
    check_eq((uintmax_t)f3, 1u, __LINE__);
    check_eq((uintmax_t)tl_pending(&t), 3u, __LINE__);
    tl_signal(&t, f1);
    check(tl_signaled(&t, f1), __LINE__);
    check(!tl_signaled(&t, f2), __LINE__);
    tl_signal(&t, f2); /* completed is now 0 */
    check(tl_signaled(&t, f1), __LINE__); /* 0xFFFFFFFF is before 0 */
    check(tl_signaled(&t, f2), __LINE__);
    check(!tl_signaled(&t, f3), __LINE__);
    check_eq((uintmax_t)tl_pending(&t), 1u, __LINE__);
    check(!tl_wait(&t, f3, 10), __LINE__); /* times out */
}

/* ---- the device as a thread, starting just before the wrap ---- */
enum { SLOTS = 8, JOBS = 20000 };
static timeline_t s_t;
static uint32_t s_in[SLOTS], s_out[SLOTS];
static atomic_uint s_doorbell; /* last fence the CPU submitted */
static atomic_bool s_stop;

static void *device(void *arg) {
    uint32_t next = (uint32_t)(uintptr_t)arg + 1u;
    while (!atomic_load(&s_stop)) {
        const uint32_t bell = atomic_load_explicit(&s_doorbell, memory_order_acquire);
        if (((bell - next) & 0x80000000u) != 0u) { /* next not submitted yet */
            sched_yield();
            continue;
        }
        s_out[next % SLOTS] = s_in[next % SLOTS] * 3u + 1u;
        tl_signal(&s_t, next);
        next++;
    }
    return NULL;
}

static void test_device_thread_through_the_wrap(void) {
    const uint32_t start = 0xFFFFFFFFu - JOBS / 2u;
    tl_init(&s_t, start);
    atomic_store(&s_doorbell, start);
    pthread_t dev;
    pthread_create(&dev, NULL, device, (void *)(uintptr_t)start);
    unsigned wrong = 0, timeouts = 0;
    uint32_t oldest = start + 1u;
    for (unsigned j = 0; j < JOBS && timeouts == 0; j++) {
        if (tl_pending(&s_t) >= SLOTS || (start + 1u + j) - oldest >= SLOTS) {
            /* reuse a slot only after its job's result has been read */
            if (!tl_wait(&s_t, oldest, 2000000u)) {
                timeouts++;
                break;
            }
            if (s_out[oldest % SLOTS] != s_in[oldest % SLOTS] * 3u + 1u) {
                wrong++;
            }
            oldest++;
        }
        const uint32_t f = tl_next(&s_t);
        s_in[f % SLOTS] = j;
        atomic_store_explicit(&s_doorbell, f, memory_order_release);
    }
    atomic_store(&s_stop, true);
    pthread_join(dev, NULL);
    check_eq((uintmax_t)timeouts, 0u, __LINE__);
    check_eq((uintmax_t)wrong, 0u, __LINE__);
    check(tl_signaled(&s_t, start + 1u + JOBS / 2u), __LINE__); /* a fence past the wrap */
}

int main(void) {
    run("basic ordering", test_basic_ordering);
    run("across the wrap", test_across_the_wrap);
    run("device thread through the wrap", test_device_thread_through_the_wrap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. fence is done when completed - fence (unsigned, modulo 2^32) is "small", that is, its top bit
 *    is clear. That's correct as long as fewer than 2^31 jobs are ever outstanding.
 *
 * 2. tl_signal publishes the job's results: release. tl_signaled precedes reading them: acquire.
 *
 * 3. Often you should: a 64-bit counter never wraps in practice. But on a 32-bit MCU a 64-bit
 *    atomic usually isn't lock-free (Cortex-M has no 64-bit exclusive load/store, so the compiler
 *    falls back to a library call that takes a lock or masks interrupts), and hardware completion
 *    registers are frequently 32 bits or fewer. The same modular comparison is used for TCP
 *    sequence numbers and RTOS tick counts.
 */
