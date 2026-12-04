/*
 * Exercise 03 - core (30 min) - The CPU side of a descriptor ring
 *
 * Network controllers, DMA engines and accelerator command queues use the same structure: a
 * ring of descriptors in shared memory, each with an ownership field. The CPU fills a
 * descriptor and sets it to "device"; the device processes it and sets it back to "CPU" with
 * the result.
 *
 *       index:   0     1     2     3     4     5     6     7
 *       own:    CPU   CPU   DEV   DEV   DEV   CPU   CPU   CPU
 *                      ▲     ▲                 ▲
 *                    tail   (device works      head
 *                (oldest     in order)      (next to fill)
 *               unreaped,
 *                done)
 *
 * Write the CPU side:
 *
 *     bool ring_submit(ring_t *r, uint32_t src, uint32_t len);   // false when full
 *     bool ring_reap(ring_t *r, uint32_t *result);               // oldest job, in order
 *
 * The device (in the checks) waits for OWN_DEV, computes src * 2 + len, writes result, and sets
 * OWN_CPU with release ordering. Details are above; implement exercise.c.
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

#define RING_LEN 8u
enum { OWN_CPU = 0, OWN_DEV = 1 };

typedef struct {
    uint32_t src, len; /* job, written by the CPU */
    uint32_t result;   /* written by the device */
    atomic_uint own;   /* OWN_DEV: the device may use it; OWN_CPU: the CPU may */
} desc_t;

typedef struct {
    desc_t d[RING_LEN];
    unsigned head; /* CPU only: next descriptor to submit (free-running counter) */
    unsigned tail; /* CPU only: next descriptor to reap */
} ring_t;

unsigned ring_in_flight(const ring_t *r); /* submitted and not yet reaped */

/* The device side (in the checks) processes descriptors in index order: it waits for OWN_DEV,
 * computes result = src * 2 + len, then sets OWN_CPU with release ordering. */

/* ===================== YOUR CODE ===================== */

void ring_init(ring_t *r) {
    for (unsigned i = 0; i < RING_LEN; i++) {
        r->d[i].src = r->d[i].len = r->d[i].result = 0;
        atomic_init(&r->d[i].own, OWN_CPU);
    }
    r->head = r->tail = 0;
}

/* Fills the next descriptor and hands it to the device. false if all RING_LEN descriptors are in
 * flight or completed-but-not-yet-reaped. */
bool ring_submit(ring_t *r, uint32_t src, uint32_t len) {
    /* TODO */
    (void)r;
    (void)src;
    (void)len;
    return false;
}

/* Takes the result of the OLDEST submitted job if the device has finished it. Results come out
 * in submission order. false if nothing is in flight or the oldest job isn't done. */
bool ring_reap(ring_t *r, uint32_t *result) {
    /* TODO */
    (void)r;
    (void)result;
    return false;
}

unsigned ring_in_flight(const ring_t *r) { return r->head - r->tail; }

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

/* ---- a step-by-step device for deterministic checks ---- */
static unsigned g_dev_index;
static bool device_step(ring_t *r) {
    desc_t *d = &r->d[g_dev_index % RING_LEN];
    if (atomic_load_explicit(&d->own, memory_order_acquire) != OWN_DEV) {
        return false;
    }
    d->result = d->src * 2u + d->len;
    atomic_store_explicit(&d->own, OWN_CPU, memory_order_release);
    g_dev_index++;
    return true;
}

static void test_submit_process_reap(void) {
    ring_t r;
    ring_init(&r);
    g_dev_index = 0;
    uint32_t res = 0;
    check(!ring_reap(&r, &res), __LINE__); /* nothing in flight */
    if (!check(ring_submit(&r, 10, 3), __LINE__)) return;
    if (!check(ring_submit(&r, 20, 4), __LINE__)) return;
    check_eq((uintmax_t)ring_in_flight(&r), 2u, __LINE__);
    check(!ring_reap(&r, &res), __LINE__); /* submitted, not processed */
    check(device_step(&r), __LINE__);
    if (!check(ring_reap(&r, &res), __LINE__)) return;
    check_eq((uintmax_t)res, 23u, __LINE__);
    check(!ring_reap(&r, &res), __LINE__); /* the second isn't done */
    check(device_step(&r), __LINE__);
    if (!check(ring_reap(&r, &res), __LINE__)) return;
    check_eq((uintmax_t)res, 44u, __LINE__);
    check_eq((uintmax_t)ring_in_flight(&r), 0u, __LINE__);
}

static void test_completed_but_unreaped_is_not_free(void) {
    ring_t r;
    ring_init(&r);
    g_dev_index = 0;
    for (uint32_t i = 0; i < RING_LEN; i++) {
        if (!check(ring_submit(&r, i, 0), __LINE__)) return;
    }
    check(!ring_submit(&r, 99, 0), __LINE__); /* full */
    while (device_step(&r)) {
    }
    /* Every descriptor is OWN_CPU again, but no result has been read. */
    check(!ring_submit(&r, 99, 0), __LINE__);
    uint32_t res = 0;
    if (!check(ring_reap(&r, &res), __LINE__)) return;
    check_eq((uintmax_t)res, 0u, __LINE__);
    check(ring_submit(&r, 99, 1), __LINE__); /* one slot freed */
    check(!ring_submit(&r, 100, 0), __LINE__);
}

static void test_wraps_around_many_times(void) {
    ring_t r;
    ring_init(&r);
    g_dev_index = 0;
    unsigned wrong = 0, reaped = 0;
    for (uint32_t i = 0; i < 100; i++) {
        if (!check(ring_submit(&r, i, 1), __LINE__)) return;
        if (i % 3u == 2u) {
            while (device_step(&r)) {
            }
            uint32_t res;
            while (ring_reap(&r, &res)) {
                if (res != reaped * 2u + 1u) {
                    wrong++;
                }
                reaped++;
            }
        }
    }
    check_eq((uintmax_t)wrong, 0u, __LINE__);
    check_eq((uintmax_t)reaped, 99u, __LINE__);
}

/* ---- the device as a thread ---- */
enum { JOBS = 20000 };
static ring_t s_r;
static atomic_bool s_stop;

static void *device(void *arg) {
    (void)arg;
    unsigned i = 0;
    while (!atomic_load(&s_stop)) {
        desc_t *d = &s_r.d[i % RING_LEN];
        if (atomic_load_explicit(&d->own, memory_order_acquire) != OWN_DEV) {
            sched_yield();
            continue;
        }
        d->result = d->src * 2u + d->len;
        atomic_store_explicit(&d->own, OWN_CPU, memory_order_release);
        i++;
    }
    return NULL;
}

static void test_concurrent_device(void) {
    ring_init(&s_r);
    pthread_t dev;
    pthread_create(&dev, NULL, device, NULL);
    uint32_t next_src = 0, reaped = 0;
    unsigned wrong = 0, idle = 0;
    while (reaped < JOBS && idle < 200000u) { /* idle: consecutive passes with no progress */
        bool progress = false;
        while (next_src < JOBS && ring_submit(&s_r, next_src, 5)) {
            next_src++;
            progress = true;
        }
        uint32_t res;
        while (ring_reap(&s_r, &res)) {
            if (res != reaped * 2u + 5u) {
                wrong++;
            }
            reaped++;
            progress = true;
        }
        if (progress) {
            idle = 0;
        } else {
            idle++;
            sched_yield();
        }
    }
    atomic_store(&s_stop, true);
    pthread_join(dev, NULL);
    check_eq((uintmax_t)reaped, (uintmax_t)((uint32_t)JOBS), __LINE__);
    check_eq((uintmax_t)wrong, 0u, __LINE__);
}

int main(void) {
    run("submit process reap", test_submit_process_reap);
    run("completed but unreaped is not free", test_completed_but_unreaped_is_not_free);
    run("wraps around many times", test_wraps_around_many_times);
    run("concurrent device", test_concurrent_device);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The OWN field alone can't tell "free" from "finished, result not read yet": both are OWN_CPU.
 *    Use the CPU's own counters: in flight is head - tail, full is RING_LEN in flight.
 *
 * 2. Submit: fields first, then own = OWN_DEV with release. Reap: check something is in flight,
 *    load own with acquire, then read result.
 *
 * 3. The release store becomes "write the fields, DMB (or clean the descriptor's cache line on a
 *    non-coherent system), write OWN", followed by a doorbell register write so the engine doesn't
 *    have to poll. Descriptors are often padded to a cache line each, so that cleaning or
 *    invalidating one never touches its neighbour.
 */
