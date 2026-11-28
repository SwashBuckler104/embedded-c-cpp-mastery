#include "api.h"

_Static_assert((BYTERING_CAP & (BYTERING_CAP - 1u)) == 0u, "capacity must be a power of two");

void br_init(bytering_t *r) {
    atomic_init(&r->head, 0u);
    atomic_init(&r->tail, 0u);
}

size_t br_write_region(bytering_t *r, uint8_t **p) {
    const unsigned head = atomic_load_explicit(&r->head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&r->tail, memory_order_acquire);
    const size_t free_space = BYTERING_CAP - (size_t)(head - tail);
    const size_t offset = head & (BYTERING_CAP - 1u);
    const size_t to_end = BYTERING_CAP - offset;
    *p = &r->buf[offset];
    return free_space < to_end ? free_space : to_end;
}

void br_write_commit(bytering_t *r, size_t n) {
    const unsigned head = atomic_load_explicit(&r->head, memory_order_relaxed);
    atomic_store_explicit(&r->head, head + (unsigned)n, memory_order_release);
}

size_t br_read_region(bytering_t *r, const uint8_t **p) {
    const unsigned tail = atomic_load_explicit(&r->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&r->head, memory_order_acquire);
    const size_t readable = (size_t)(head - tail);
    const size_t offset = tail & (BYTERING_CAP - 1u);
    const size_t to_end = BYTERING_CAP - offset;
    *p = &r->buf[offset];
    return readable < to_end ? readable : to_end;
}

void br_read_commit(bytering_t *r, size_t n) {
    const unsigned tail = atomic_load_explicit(&r->tail, memory_order_relaxed);
    atomic_store_explicit(&r->tail, tail + (unsigned)n, memory_order_release);
}
