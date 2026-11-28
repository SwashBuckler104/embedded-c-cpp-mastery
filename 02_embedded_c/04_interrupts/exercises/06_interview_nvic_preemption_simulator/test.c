#include <string.h>

#include "api.h"
#include "emb_test.h"

static nvic_t make(uint32_t prigroup) {
    nvic_t n;
    memset(&n, 0, sizeof n);
    n.prigroup = prigroup;
    n.bits = 4;
    n.enabled = 0xFFFFFFFFu;
    return n;
}

TEST(most_urgent_pending_runs_first) {
    nvic_t n = make(3); /* 4 group bits, no sub bits */
    n.prio[3] = 10;
    n.prio[7] = 2;
    n.prio[9] = 6;
    nvic_set_pending(&n, 3);
    nvic_set_pending(&n, 7);
    nvic_set_pending(&n, 9);
    CHECK_EQ(nvic_next(&n), 7);
}

TEST(preemption_needs_strictly_higher_group_priority) {
    nvic_t n = make(3);
    n.prio[1] = 5;
    n.prio[2] = 5;
    n.prio[4] = 4;
    nvic_set_pending(&n, 1);
    nvic_enter(&n, 1);
    nvic_set_pending(&n, 2); /* same priority: waits */
    CHECK_EQ(nvic_next(&n), -1);
    nvic_set_pending(&n, 4); /* more urgent: preempts (nests) */
    CHECK_EQ(nvic_next(&n), 4);
    nvic_enter(&n, 4);
    CHECK_EQ(nvic_next(&n), -1);
    nvic_exit(&n, 4);
    CHECK_EQ(nvic_next(&n), -1); /* back in IRQ 1: 2 still can't preempt */
    nvic_exit(&n, 1);
    CHECK_EQ(nvic_next(&n), 2); /* thread mode: now it runs (tail-chained on real hardware) */
}

TEST(subpriority_orders_but_never_preempts) {
    nvic_t n = make(5); /* 2 group bits, 2 sub bits: prio = group << 2 | sub */
    n.prio[10] = (1u << 2) | 3u; /* group 1, sub 3 */
    n.prio[11] = (1u << 2) | 0u; /* group 1, sub 0 */
    n.prio[12] = (1u << 2) | 1u; /* group 1, sub 1 */
    nvic_set_pending(&n, 10);
    nvic_set_pending(&n, 11);
    CHECK_EQ(nvic_next(&n), 11); /* same group: lower sub wins */
    nvic_enter(&n, 11);
    nvic_set_pending(&n, 12);
    CHECK_EQ(nvic_next(&n), -1); /* lower sub than 11? irrelevant: same group never preempts */
    nvic_exit(&n, 11);
    CHECK_EQ(nvic_next(&n), 12);
}

TEST(ties_go_to_the_lowest_irq_number) {
    nvic_t n = make(3);
    n.prio[20] = 3;
    n.prio[6] = 3;
    nvic_set_pending(&n, 20);
    nvic_set_pending(&n, 6);
    CHECK_EQ(nvic_next(&n), 6);
}

TEST(disabled_and_active_irqs_are_not_taken) {
    nvic_t n = make(3);
    n.prio[2] = 1;
    n.prio[3] = 2;
    n.enabled &= ~(1u << 2);
    nvic_set_pending(&n, 2);
    nvic_set_pending(&n, 3);
    CHECK_EQ(nvic_next(&n), 3);
    nvic_enter(&n, 3);
    nvic_set_pending(&n, 3); /* re-pended while running */
    CHECK_EQ(nvic_next(&n), -1);
    nvic_exit(&n, 3);
    CHECK_EQ(nvic_next(&n), 3);
}
