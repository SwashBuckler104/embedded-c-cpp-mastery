#include "api.h"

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
