/*
 * Solution 06 - Simulate NVIC preemption
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

static void split(const nvic_t *n, unsigned irq, uint32_t *group, uint32_t *sub) {
    uint32_t g = n->prigroup & 7u;
    uint32_t sub_bits = (g + n->bits) < 7u ? 0u : g + n->bits - 7u;
    *group = (uint32_t)n->prio[irq] >> sub_bits;
    *sub = (uint32_t)n->prio[irq] & ((1u << sub_bits) - 1u);
}

void nvic_set_pending(nvic_t *n, unsigned irq) { n->pending |= 1u << irq; }

int nvic_next(const nvic_t *n) {
    uint32_t exec = 256u; /* thread mode: less urgent than any group priority */
    for (unsigned i = 0; i < NIRQ; i++) {
        if (n->active & (1u << i)) {
            uint32_t g, s;
            split(n, i, &g, &s);
            if (g < exec) {
                exec = g;
            }
        }
    }
    int best = -1;
    uint32_t best_g = 0, best_s = 0;
    uint32_t candidates = n->pending & n->enabled & ~n->active;
    for (unsigned i = 0; i < NIRQ; i++) {
        if (!(candidates & (1u << i))) {
            continue;
        }
        uint32_t g, s;
        split(n, i, &g, &s);
        if (g >= exec) {
            continue; /* doesn't preempt what's running */
        }
        if (best < 0 || g < best_g || (g == best_g && s < best_s)) {
            best = (int)i; /* ascending i: equal (g, s) keeps the lower number */
            best_g = g;
            best_s = s;
        }
    }
    return best;
}

void nvic_enter(nvic_t *n, unsigned irq) {
    n->pending &= ~(1u << irq);
    n->active |= 1u << irq;
}

void nvic_exit(nvic_t *n, unsigned irq) { n->active &= ~(1u << irq); }

/* ============ CHECKS (same as exercise.c) ============ */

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
