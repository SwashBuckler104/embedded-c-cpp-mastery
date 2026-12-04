/*
 * Exercise 03 - core (15-20 min) - Find the bug: publishing data with a volatile flag
 *
 * A sensor thread fills a sample struct and sets a volatile bool full flag. The control thread
 * spins on the flag, copies the sample and clears the flag. It "works" on x86 at -O0. On a
 * dual-core ARM (or with a different optimiser), the consumer sometimes reads a half-written
 * sample, and TSan reports data races on both the sample and the flag.
 *
 *     typedef struct { int32_t x, y, z; uint32_t seq; } sample_t;
 *     // producer: waits until the slot is empty, then fills it
 *     void mailbox_publish(const sample_t *s);
 *     // consumer: true (and the sample) if one was waiting
 *     bool mailbox_take(sample_t *out);
 *
 * Fix exercise.c with C11 atomics. Run it with --preset tsan.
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

typedef struct {
    int32_t x, y, z;
    uint32_t seq;
} sample_t;

/* ===================== YOUR CODE ===================== */

static sample_t s_slot;
static volatile bool s_full;

void mailbox_publish(const sample_t *s) {
    while (s_full) {
        sched_yield(); /* wait for the consumer to empty the slot */
    }
    s_slot = *s;
    s_full = true;
}

bool mailbox_take(sample_t *out) {
    if (!s_full) {
        return false;
    }
    *out = s_slot;
    s_full = false;
    return true;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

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

enum { N = 20000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint32_t i = 1; i <= N; i++) {
        const sample_t s = {(int32_t)i, 2 * (int32_t)i, -3 * (int32_t)i, i};
        mailbox_publish(&s);
    }
    return NULL;
}

static void test_every_sample_whole_and_in_order(void) {
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    uint32_t expect = 1;
    int torn = 0;
    int out_of_order = 0;
    while (expect <= N) {
        sample_t s;
        if (mailbox_take(&s)) {
            const int32_t q = (int32_t)s.seq;
            torn += (s.x != q || s.y != 2 * q || s.z != -3 * q);
            out_of_order += (s.seq != expect);
            expect++;
        } else {
            sched_yield();
        }
    }
    pthread_join(t, NULL);
    check_eq((uintmax_t)torn, 0, __LINE__);
    check_eq((uintmax_t)out_of_order, 0, __LINE__);
}

int main(void) {
    run("every sample whole and in order", test_every_sample_whole_and_in_order);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. volatile stops the compiler caching full, but it doesn't order the writes to the sample
 *    before the write to the flag, for the compiler or for the CPU.
 *
 * 2. Make the flag an atomic_bool. The producer stores true with memory_order_release, after
 *    writing the data. The consumer loads it with memory_order_acquire, before reading the data.
 *
 * 3. The consumer's "slot is free again" store is also a release, and the producer's
 *    wait-for-empty load is an acquire. That stops the producer overwriting a sample the consumer
 *    is still copying.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does it seem to work on x86? (x86's strong ordering keeps stores in order in hardware,
 *     but the compiler may still reorder. ARM's weaker model can reorder in hardware too.)
 *   - On a single-core Cortex-M with an ISR as the producer, is volatile plus a compiler barrier
 *     enough? (Practically yes, since one core sees its own stores in order. Atomics express the
 *     intent portably and cost nothing extra there.)
 */
