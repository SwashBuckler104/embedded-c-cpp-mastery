#include "api.h"

void ring_init(ring_t *r) {
    for (unsigned i = 0; i < RING_LEN; i++) {
        r->d[i].src = r->d[i].len = r->d[i].result = 0;
        atomic_init(&r->d[i].own, OWN_CPU);
    }
    r->head = r->tail = 0;
}

bool ring_submit(ring_t *r, uint32_t src, uint32_t len) {
    /* "Full" comes from the CPU's own counters, not from the OWN bit: a descriptor the device has
     * finished is OWN_CPU again, but its result hasn't been read. Reusing it would lose it. */
    if (r->head - r->tail == RING_LEN) {
        return false;
    }
    desc_t *d = &r->d[r->head % RING_LEN];
    d->src = src;
    d->len = len;
    /* Hand over last, with release: the device's acquire of OWN_DEV sees src and len. */
    atomic_store_explicit(&d->own, OWN_DEV, memory_order_release);
    r->head++;
    return true;
}

bool ring_reap(ring_t *r, uint32_t *result) {
    if (r->head == r->tail) {
        return false; /* nothing in flight: an idle descriptor is OWN_CPU too */
    }
    desc_t *d = &r->d[r->tail % RING_LEN];
    if (atomic_load_explicit(&d->own, memory_order_acquire) != OWN_CPU) {
        return false;
    }
    *result = d->result; /* after the acquire: the device's write is visible */
    r->tail++;
    return true;
}

unsigned ring_in_flight(const ring_t *r) { return r->head - r->tail; }
