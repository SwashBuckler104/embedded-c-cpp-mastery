#include "api.h"

void ring_init(ring_t *r) {
    for (unsigned i = 0; i < RING_LEN; i++) {
        r->d[i].src = r->d[i].len = r->d[i].result = 0;
        atomic_init(&r->d[i].own, OWN_CPU);
    }
    r->head = r->tail = 0;
}

bool ring_submit(ring_t *r, uint32_t src, uint32_t len) {
    /* TODO */
    (void)r;
    (void)src;
    (void)len;
    return false;
}

bool ring_reap(ring_t *r, uint32_t *result) {
    /* TODO */
    (void)r;
    (void)result;
    return false;
}

unsigned ring_in_flight(const ring_t *r) { return r->head - r->tail; }
