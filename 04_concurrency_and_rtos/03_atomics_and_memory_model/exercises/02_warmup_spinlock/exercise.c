/*
 * Exercise 02 - warm-up (15 min) - A test-and-set spinlock
 *
 * The simplest lock: one atomic_flag. test_and_set atomically sets it and returns the old
 * value. If the old value was clear, you own the lock. Spinlocks protect very short critical
 * sections between cores (an SMP kernel, a multicore DSP, a shared mailbox between Cortex-A and
 * Cortex-M).
 *
 *     typedef struct { atomic_flag flag; } spinlock_t;
 *     void spin_init(spinlock_t *l);
 *     void spin_lock(spinlock_t *l);
 *     bool spin_trylock(spinlock_t *l);   // true if acquired, never blocks
 *     void spin_unlock(spinlock_t *l);
 *
 * RULES
 *   - Lock with acquire ordering and unlock with release ordering, so data written inside the
 *     critical section is visible to the next owner. The checks protects a plain (non-atomic)
 *     counter with your lock, and TSan verifies the ordering.
 *   - Spin politely: sched_yield() (on bare metal, a WFE/pause hint) inside the wait loop.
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
    atomic_flag flag;
} spinlock_t;

/* ===================== YOUR CODE ===================== */

void spin_init(spinlock_t *l) { atomic_flag_clear(&l->flag); }

void spin_lock(spinlock_t *l) { (void)l; /* TODO */ }

bool spin_trylock(spinlock_t *l) {
    (void)l;
    return true; /* TODO */
}

void spin_unlock(spinlock_t *l) { (void)l; /* TODO */ }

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

static spinlock_t s_lock;
static uint64_t s_plain_counter; /* NOT atomic: only the spinlock protects it */

static void *worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 50000; i++) {
        spin_lock(&s_lock);
        s_plain_counter++;
        spin_unlock(&s_lock);
    }
    return NULL;
}

static void test_mutual_exclusion_and_visibility(void) {
    spin_init(&s_lock);
    pthread_t t[4];
    for (int i = 0; i < 4; i++) {
        pthread_create(&t[i], NULL, worker, NULL);
    }
    for (int i = 0; i < 4; i++) {
        pthread_join(t[i], NULL);
    }
    check_eq((uintmax_t)s_plain_counter, 200000u, __LINE__);
}

static void test_trylock_semantics(void) {
    spin_init(&s_lock);
    check(spin_trylock(&s_lock), __LINE__);
    check(!spin_trylock(&s_lock), __LINE__); /* already held */
    spin_unlock(&s_lock);
    check(spin_trylock(&s_lock), __LINE__);
    spin_unlock(&s_lock);
}

int main(void) {
    run("mutual exclusion and visibility", test_mutual_exclusion_and_visibility);
    run("trylock semantics", test_trylock_semantics);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. while (atomic_flag_test_and_set_explicit(&l->flag, memory_order_acquire)) sched_yield();
 *
 * 2. atomic_flag_clear_explicit(&l->flag, memory_order_release) unlocks.
 *
 * 3. Initialise with ATOMIC_FLAG_INIT, or clear it in spin_init.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is a spinlock pointless (or harmful) on a single-core MCU? (The holder can't run while
 *     you spin. Disable interrupts instead.)
 *   - Test-and-test-and-set: why spin on a plain load before attempting the RMW? (It reduces
 *     cache-line ping-pong between cores.)
 *   - Why must RTOS tasks never spin-wait on a lower-priority task? (With strict priority
 *     scheduling the lower task never runs.)
 */
