#include "api.h"

_Static_assert((RB_CAP & (RB_CAP - 1u)) == 0u, "RB_CAP must be a power of two");

void rb_init(ringbuf_t *r) {
    r->head = 0;
    r->tail = 0;
}

bool rb_push(ringbuf_t *r, uint8_t v) {
    if (r->head - r->tail == RB_CAP) {
        return false;
    }
    r->buf[r->head & (RB_CAP - 1u)] = v;
    r->head++;
    return true;
}

bool rb_pop(ringbuf_t *r, uint8_t *out) {
    if (r->head == r->tail) {
        return false;
    }
    *out = r->buf[r->tail & (RB_CAP - 1u)];
    r->tail++;
    return true;
}

bool rb_peek(const ringbuf_t *r, uint8_t *out) {
    if (r->head == r->tail) {
        return false;
    }
    *out = r->buf[r->tail & (RB_CAP - 1u)];
    return true;
}

size_t rb_count(const ringbuf_t *r) { return (size_t)(r->head - r->tail); }
