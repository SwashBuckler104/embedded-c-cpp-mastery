/*
 * Solution 05 - Share a counter with an ISR: the critical section
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <threads.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t (*irq_save)(void);
    void (*irq_restore)(uint32_t state);
} irq_ops_t;

/* ===================== SOLUTION ===================== */

static const irq_ops_t *s_ops;
static uint32_t s_pending;

void events_init(const irq_ops_t *ops) {
    s_ops = ops;
    s_pending = 0;
}

void events_post_from_isr(uint32_t n) {
    s_pending += n; /* the main loop can't preempt an ISR: no masking needed here */
}

uint32_t events_take(void) {
    const uint32_t saved = s_ops->irq_save(); /* begin critical section */
    const uint32_t n = s_pending;
    s_pending = 0;
    s_ops->irq_restore(saved);                /* restore, don't blindly enable */
    return n;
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

/* "Interrupts masked" == holding this lock. The ISR thread takes it while it
 * runs, so it can never interleave with a masked region of the main loop. */
static mtx_t s_irq_lock; /* set up by mtx_init at the start of main() */
static int s_masked_depth;   /* protected by s_irq_lock */
static bool s_restored_wrongly;

static uint32_t irq_save(void) {
    mtx_lock(&s_irq_lock);
    return (uint32_t)s_masked_depth++;
}
static void irq_restore(uint32_t state) {
    s_masked_depth--;
    if ((uint32_t)s_masked_depth != state) {
        s_restored_wrongly = true;
    }
    mtx_unlock(&s_irq_lock);
}
static const irq_ops_t kOps = {irq_save, irq_restore};

enum { ISR_FIRES = 200000 };
static atomic_bool s_isr_done;

static int isr_thread(void *arg) {
    (void)arg;
    for (int i = 0; i < ISR_FIRES; i++) {
        mtx_lock(&s_irq_lock); /* an ISR runs to completion, unpreempted by main */
        events_post_from_isr(1);
        mtx_unlock(&s_irq_lock);
    }
    atomic_store(&s_isr_done, true);
    return 0;
}

static void test_no_event_lost(void) {
    events_init(&kOps);
    thrd_t isr;
    thrd_create(&isr, isr_thread, NULL);
    uint64_t total = 0;
    while (!atomic_load(&s_isr_done)) {
        total += events_take();
    }
    thrd_join(isr, NULL);
    total += events_take();
    check_eq((uintmax_t)total, (uintmax_t)((uint64_t)ISR_FIRES), __LINE__);
    check(!s_restored_wrongly, __LINE__);
}

int main(void) {
    mtx_init(&s_irq_lock, mtx_plain);
    run("no event lost", test_no_event_lost);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
