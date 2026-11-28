#include "api.h"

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
