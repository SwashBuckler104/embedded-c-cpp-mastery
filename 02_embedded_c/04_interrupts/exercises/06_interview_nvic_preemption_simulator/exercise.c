/*
 * Exercise 06 - interview (35-45 min) - Simulate NVIC preemption
 *
 * "Two interrupts become pending while a third is running. Which one runs next, and does it
 * preempt?" Answering that precisely is what interrupt-priority design is about. Write the
 * decision logic of an NVIC:
 *
 *     #define NIRQ 32
 *     typedef struct {
 *         uint8_t  prio[NIRQ];   // priority value 0..2^bits-1, lower = more urgent
 *         uint32_t enabled, pending, active;   // one bit per IRQ
 *         // splits prio into group (preemption) and sub priority, as in exercise 02
 *         uint32_t prigroup;
 *         uint32_t bits;         // implemented priority bits
 *     } nvic_t;
 *
 *     void nvic_set_pending(nvic_t *n, unsigned irq);
 *     int  nvic_next(const nvic_t *n);     // IRQ that would be taken now, or -1
 *     void nvic_enter(nvic_t *n, unsigned irq);   // pending -> active
 *     void nvic_exit(nvic_t *n, unsigned irq);    // active -> inactive
 *
 * THE RULES
 *   - The execution priority is the lowest group priority among active IRQs, or "thread mode"
 *     (lower urgency than every IRQ) if none is active.
 *   - A pending, enabled IRQ is taken only if its group priority is strictly lower (more urgent)
 *     than the execution priority. Equal group priority never preempts, whatever the subpriority.
 *   - Among the IRQs that qualify: the lowest group priority wins, then the lowest subpriority,
 *     then the lowest IRQ number.
 *   - An IRQ that's already active can't be taken again until it exits (its pending bit can be
 *     set again meanwhile, and it runs after it exits).
 *
 *   Expected complexity: O(NIRQ) per decision.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NIRQ 32
typedef struct {
    uint8_t prio[NIRQ];
    uint32_t enabled, pending, active;
    uint32_t prigroup;
    uint32_t bits;
} nvic_t;

/* ===================== YOUR CODE ===================== */

void nvic_set_pending(nvic_t *n, unsigned irq) { n->pending |= 1u << irq; }

int nvic_next(const nvic_t *n) {
    /* TODO: this takes the lowest-numbered pending IRQ and ignores priorities */
    for (unsigned i = 0; i < NIRQ; i++) {
        if (n->pending & (1u << i)) {
            return (int)i;
        }
    }
    return -1;
}

void nvic_enter(nvic_t *n, unsigned irq) {
    n->pending &= ~(1u << irq);
    n->active |= 1u << irq;
}

void nvic_exit(nvic_t *n, unsigned irq) { n->active &= ~(1u << irq); }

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

static nvic_t make(uint32_t prigroup) {
    nvic_t n;
    memset(&n, 0, sizeof n);
    n.prigroup = prigroup;
    n.bits = 4;
    n.enabled = 0xFFFFFFFFu;
    return n;
}

static void test_most_urgent_pending_runs_first(void) {
    nvic_t n = make(3); /* 4 group bits, no sub bits */
    n.prio[3] = 10;
    n.prio[7] = 2;
    n.prio[9] = 6;
    nvic_set_pending(&n, 3);
    nvic_set_pending(&n, 7);
    nvic_set_pending(&n, 9);
    check_eq((uintmax_t)nvic_next(&n), 7, __LINE__);
}

static void test_preemption_needs_strictly_higher_group_priority(void) {
    nvic_t n = make(3);
    n.prio[1] = 5;
    n.prio[2] = 5;
    n.prio[4] = 4;
    nvic_set_pending(&n, 1);
    nvic_enter(&n, 1);
    nvic_set_pending(&n, 2); /* same priority: waits */
    check_eq((uintmax_t)nvic_next(&n), (uintmax_t)(-1), __LINE__);
    nvic_set_pending(&n, 4); /* more urgent: preempts (nests) */
    check_eq((uintmax_t)nvic_next(&n), 4, __LINE__);
    nvic_enter(&n, 4);
    check_eq((uintmax_t)nvic_next(&n), (uintmax_t)(-1), __LINE__);
    nvic_exit(&n, 4);
    /* back in IRQ 1: 2 still can't preempt */
    check_eq((uintmax_t)nvic_next(&n), (uintmax_t)(-1), __LINE__);
    nvic_exit(&n, 1);
    /* thread mode: now it runs (tail-chained on real hardware) */
    check_eq((uintmax_t)nvic_next(&n), 2, __LINE__);
}

static void test_subpriority_orders_but_never_preempts(void) {
    nvic_t n = make(5); /* 2 group bits, 2 sub bits: prio = group << 2 | sub */
    n.prio[10] = (1u << 2) | 3u; /* group 1, sub 3 */
    n.prio[11] = (1u << 2) | 0u; /* group 1, sub 0 */
    n.prio[12] = (1u << 2) | 1u; /* group 1, sub 1 */
    nvic_set_pending(&n, 10);
    nvic_set_pending(&n, 11);
    check_eq((uintmax_t)nvic_next(&n), 11, __LINE__); /* same group: lower sub wins */
    nvic_enter(&n, 11);
    nvic_set_pending(&n, 12);
    /* lower sub than 11? irrelevant: same group never preempts */
    check_eq((uintmax_t)nvic_next(&n), (uintmax_t)(-1), __LINE__);
    nvic_exit(&n, 11);
    check_eq((uintmax_t)nvic_next(&n), 12, __LINE__);
}

static void test_ties_go_to_the_lowest_irq_number(void) {
    nvic_t n = make(3);
    n.prio[20] = 3;
    n.prio[6] = 3;
    nvic_set_pending(&n, 20);
    nvic_set_pending(&n, 6);
    check_eq((uintmax_t)nvic_next(&n), 6, __LINE__);
}

static void test_disabled_and_active_irqs_are_not_taken(void) {
    nvic_t n = make(3);
    n.prio[2] = 1;
    n.prio[3] = 2;
    n.enabled &= ~(1u << 2);
    nvic_set_pending(&n, 2);
    nvic_set_pending(&n, 3);
    check_eq((uintmax_t)nvic_next(&n), 3, __LINE__);
    nvic_enter(&n, 3);
    nvic_set_pending(&n, 3); /* re-pended while running */
    check_eq((uintmax_t)nvic_next(&n), (uintmax_t)(-1), __LINE__);
    nvic_exit(&n, 3);
    check_eq((uintmax_t)nvic_next(&n), 3, __LINE__);
}

int main(void) {
    run("most urgent pending runs first", test_most_urgent_pending_runs_first);
    run("preemption needs strictly higher group priority",
        test_preemption_needs_strictly_higher_group_priority);
    run("subpriority orders but never preempts", test_subpriority_orders_but_never_preempts);
    run("ties go to the lowest irq number", test_ties_go_to_the_lowest_irq_number);
    run("disabled and active irqs are not taken", test_disabled_and_active_irqs_are_not_taken);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Split a priority with the formula from exercise 02: group = prio >> sub_bits, sub = prio &
 *    ((1 << sub_bits) - 1).
 *
 * 2. Execution priority: loop over active IRQs, keeping the minimum group. Use a value such as 256
 *    for thread mode, larger than any group.
 *
 * 3. Candidates are pending & enabled & ~active. Track the best by comparing (group, sub, irq) in
 *    that order.
 *
 * FOLLOW-UP QUESTIONS
 *   - What are tail-chaining and late arrival, and how do they change the timing (not the order)?
 *   - Why does FreeRTOS on Cortex-M require all priority bits to be preemption bits (PRIGROUP 3
 *     on a 4-bit device)?
 */
