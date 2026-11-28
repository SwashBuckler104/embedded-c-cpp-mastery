#include "api.h"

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
