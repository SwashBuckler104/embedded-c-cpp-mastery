#include "api.h"

void q_init(queue_t *q) {
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
}

bool q_push(queue_t *q, uint64_t v) {
    const unsigned head = atomic_load_explicit(&q->head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_acquire); /* slot freed */
    if (head - tail == Q_CAP) {
        return false;
    }
    q->buf[head % Q_CAP] = v;
    atomic_store_explicit(&q->head, head + 1u, memory_order_release); /* publish the data */
    return true;
}

bool q_pop(queue_t *q, uint64_t *out) {
    const unsigned tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&q->head, memory_order_acquire); /* data visible */
    if (head == tail) {
        return false;
    }
    *out = q->buf[tail % Q_CAP];
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_release); /* done reading */
    return true;
}
