#include "api.h"

void spsc_init(spsc_t *q) {
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
}

bool spsc_push(spsc_t *q, uint32_t v) {
    (void)q;
    (void)v;
    return false; /* TODO */
}

bool spsc_pop(spsc_t *q, uint32_t *out) {
    (void)q;
    (void)out;
    return false; /* TODO */
}
