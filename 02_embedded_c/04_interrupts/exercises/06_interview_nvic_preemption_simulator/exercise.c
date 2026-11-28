#include "api.h"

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
