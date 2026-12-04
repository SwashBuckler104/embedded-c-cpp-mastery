/*
 * Exercise 03 - core (25-35 min) - A lock-free SPSC queue: ISR to task
 *
 * Turn exercise 01's ring buffer into a wait-free single-producer single-consumer queue that an
 * ISR (producer) and a task (consumer) can use concurrently, without disabling interrupts.
 *
 *     #define SPSC_CAP 64u   // power of two
 *     typedef struct {
 *         uint32_t buf[SPSC_CAP];
 *         _Alignas(64) atomic_uint head;   // written only by the producer
 *         _Alignas(64) atomic_uint tail;   // written only by the consumer
 *     } spsc_t;
 *
 *     void spsc_init(spsc_t *q);
 *     bool spsc_push(spsc_t *q, uint32_t v);      // producer only; false if full
 *     bool spsc_pop(spsc_t *q, uint32_t *out);    // consumer only; false if empty
 *
 * RULES
 *   - Each side writes only its own index. There are no read-modify-writes on shared variables,
 *     so plain atomic loads and stores are enough.
 *   - Producer: read its own head relaxed, read tail with acquire (the slot really is free),
 *     write the slot, publish head + 1 with release.
 *   - Consumer: mirror image. Read head with acquire (the slot really is written), read the slot,
 *     publish tail + 1 with release.
 *   - TSan-clean, in order, with no loss across 500,000 items (the checks test all three).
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
#include <unistd.h>

#define SPSC_CAP 64u
typedef struct {
    uint32_t buf[SPSC_CAP];
    _Alignas(64) atomic_uint head;
    _Alignas(64) atomic_uint tail;
} spsc_t;

/* ===================== YOUR CODE ===================== */

void spsc_init(spsc_t *q) {
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
}

bool spsc_push(spsc_t *q, uint32_t v) {
    (void)q;
    (void)v;
    return false; /* TODO */
}

bool spsc_pop(spsc_t *q, uint32_t *out) {
    (void)q;
    (void)out;
    return false; /* TODO */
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

/* An unimplemented queue makes the producer spin forever: fail, don't hang. */
__attribute__((constructor)) static void arm_watchdog(void) { alarm(30); }

static spsc_t s_q;
enum { N = 500000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint32_t v = 1; v <= N; v++) {
        while (!spsc_push(&s_q, v)) {
            sched_yield();
        }
    }
    return NULL;
}

static void test_single_threaded_capacity(void) {
    spsc_init(&s_q);
    for (uint32_t i = 0; i < SPSC_CAP; i++) {
        check(spsc_push(&s_q, i), __LINE__);
    }
    check(!spsc_push(&s_q, 999), __LINE__);
    uint32_t v;
    check(spsc_pop(&s_q, &v) && v == 0, __LINE__);
    check(spsc_push(&s_q, 999), __LINE__);
}

static void test_concurrent_in_order_no_loss(void) {
    spsc_init(&s_q);
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    uint32_t expect = 1;
    int bad = 0;
    uint64_t spins = 0;
    while (expect <= N && spins < 2000000000u) {
        uint32_t v;
        if (spsc_pop(&s_q, &v)) {
            bad += (v != expect);
            expect++;
        } else {
            spins++;
        }
    }
    pthread_join(t, NULL);
    check_eq((uintmax_t)expect, (uintmax_t)(N + 1u), __LINE__);
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("single threaded capacity", test_single_threaded_capacity);
    run("concurrent in order no loss", test_concurrent_in_order_no_loss);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Start from the single-threaded ring buffer. Change the index fields to atomic_uint, and
 *    decide the order of each load and store.
 *
 * 2. The release on head is what makes the slot's contents visible before the consumer is allowed
 *    to read it.
 *
 * 3. Why _Alignas(64) on the indices? Without it, both indices share a cache line, and every push
 *    invalidates the consumer's cached copy (false sharing). It's harmless on a single-core MCU.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does SPSC need no CAS, while MPSC does? (Two producers would both read the same head
 *     and claim the same slot.)
 *   - On a single-core Cortex-M, what do the acquire and release compile to? (Plain LDR/STR plus
 *     compiler ordering. On multicore, a DMB.)
 *   - What should a UART ISR do when push fails? (Count an overrun, drop the byte, never block.)
 */
