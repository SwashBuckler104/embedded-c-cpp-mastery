#include "api.h"

_Static_assert((SPSC_CAP & (SPSC_CAP - 1u)) == 0u, "SPSC_CAP must be a power of two");

void spsc_init(spsc_t *q) {
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
}

bool spsc_push(spsc_t *q, uint32_t v) {
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed); /* our own */
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_acquire); /* consumer's */
    if (head - tail == SPSC_CAP) {
        return false;
    }
    q->buf[head & (SPSC_CAP - 1u)] = v;
    atomic_store_explicit(&q->head, head + 1u, memory_order_release); /* publish the slot */
    return true;
}

bool spsc_pop(spsc_t *q, uint32_t *out) {
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&q->head, memory_order_acquire);
    if (head == tail) {
        return false;
    }
    *out = q->buf[tail & (SPSC_CAP - 1u)];
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_release); /* free the slot */
    return true;
}
