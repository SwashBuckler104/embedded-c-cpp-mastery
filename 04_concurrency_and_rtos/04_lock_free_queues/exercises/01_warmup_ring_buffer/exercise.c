#include "api.h"

void rb_init(ringbuf_t *r) {
    r->head = 0;
    r->tail = 0;
}

bool rb_push(ringbuf_t *r, uint8_t v) {
    (void)r;
    (void)v;
    return false; /* TODO */
}

bool rb_pop(ringbuf_t *r, uint8_t *out) {
    (void)r;
    (void)out;
    return false; /* TODO */
}

bool rb_peek(const ringbuf_t *r, uint8_t *out) {
    (void)r;
    (void)out;
    return false; /* TODO */
}

size_t rb_count(const ringbuf_t *r) {
    (void)r;
    return 0; /* TODO */
}
