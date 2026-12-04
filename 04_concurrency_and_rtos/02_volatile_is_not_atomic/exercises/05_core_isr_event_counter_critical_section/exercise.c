/*
 * Exercise 05 - core (20 min) - Share a counter with an ISR: the critical section
 *
 * An ISR adds to a pending-events counter. The main loop takes the whole count and resets it.
 * On a Cortex-M, pending += n in the ISR is safe, because the main loop can't interrupt the
 * ISR. But the main loop's read-and-clear can be interrupted between the read and the write,
 * and then the ISR's events are wiped out.
 *
 * Protect the main loop's side with a critical section built from the injected primitives (on a
 * real Cortex-M: save PRIMASK, cpsid i, then restore the saved value):
 *
 *     typedef struct {
 *         uint32_t (*irq_save)(void);          // mask interrupts, return the previous state
 *         void (*irq_restore)(uint32_t state); // restore exactly that state
 *     } irq_ops_t;
 *
 *     void     events_init(const irq_ops_t *ops);
 *     void     events_post_from_isr(uint32_t n);   // ISR context: already atomic w.r.t. main
 *     // main loop: return the pending count and reset it
 *     uint32_t events_take(void);
 *
 * The checks run a real "ISR" thread. While it executes events_post_from_isr, it holds the same
 * lock the fake irq_save takes, so it behaves exactly like an interrupt that can't fire while
 * interrupts are masked. Run it with --preset tsan.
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
    uint32_t (*irq_save)(void);
    void (*irq_restore)(uint32_t state);
} irq_ops_t;

/* ===================== YOUR CODE ===================== */

static const irq_ops_t *s_ops;
static uint32_t s_pending;

void events_init(const irq_ops_t *ops) {
    s_ops = ops;
    s_pending = 0;
}

void events_post_from_isr(uint32_t n) { s_pending += n; }

uint32_t events_take(void) {
    const uint32_t n = s_pending; /* TODO: an ISR between these lines is lost */
    s_pending = 0;
    return n;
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

/* "Interrupts masked" == holding this lock. The ISR thread takes it while it
 * runs, so it can never interleave with a masked region of the main loop. */
static pthread_mutex_t s_irq_lock = PTHREAD_MUTEX_INITIALIZER;
static int s_masked_depth;   /* protected by s_irq_lock */
static bool s_restored_wrongly;

static uint32_t irq_save(void) {
    pthread_mutex_lock(&s_irq_lock);
    return (uint32_t)s_masked_depth++;
}
static void irq_restore(uint32_t state) {
    s_masked_depth--;
    if ((uint32_t)s_masked_depth != state) {
        s_restored_wrongly = true;
    }
    pthread_mutex_unlock(&s_irq_lock);
}
static const irq_ops_t kOps = {irq_save, irq_restore};

enum { ISR_FIRES = 200000 };
static atomic_bool s_isr_done;

static void *isr_thread(void *arg) {
    (void)arg;
    for (int i = 0; i < ISR_FIRES; i++) {
        pthread_mutex_lock(&s_irq_lock); /* an ISR runs to completion, unpreempted by main */
        events_post_from_isr(1);
        pthread_mutex_unlock(&s_irq_lock);
    }
    atomic_store(&s_isr_done, true);
    return NULL;
}

static void test_no_event_lost(void) {
    events_init(&kOps);
    pthread_t isr;
    pthread_create(&isr, NULL, isr_thread, NULL);
    uint64_t total = 0;
    while (!atomic_load(&s_isr_done)) {
        total += events_take();
    }
    pthread_join(isr, NULL);
    total += events_take();
    check_eq((uintmax_t)total, (uintmax_t)((uint64_t)ISR_FIRES), __LINE__);
    check(!s_restored_wrongly, __LINE__);
}

int main(void) {
    run("no event lost", test_no_event_lost);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. const uint32_t s = ops->irq_save(); n = pending; pending = 0; ops->irq_restore(s); return n;
 *
 * 2. Restore the saved state rather than unconditionally enabling interrupts, so events_take also
 *    works when called from code that already masked them.
 *
 * 3. Keep the masked region down to these two statements. Interrupt latency is the price of every
 *    masked cycle.
 *
 * FOLLOW-UP QUESTIONS
 *   - PRIMASK vs BASEPRI: what does masking with BASEPRI allow that PRIMASK doesn't?
 *     (Higher-priority interrupts that don't touch this data still run.)
 *   - Could you avoid masking entirely? (Use an atomic exchange, or have the ISR only increment a
 *     free-running counter and let main compute the difference from its last snapshot.)
 */
