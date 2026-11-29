#ifndef DRING_API_H
#define DRING_API_H
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#define RING_LEN 8u
enum { OWN_CPU = 0, OWN_DEV = 1 };

typedef struct {
    uint32_t src, len; /* job, written by the CPU */
    uint32_t result;   /* written by the device */
    atomic_uint own;   /* OWN_DEV: the device may use it; OWN_CPU: the CPU may */
} desc_t;

typedef struct {
    desc_t d[RING_LEN];
    unsigned head; /* CPU only: next descriptor to submit (free-running counter) */
    unsigned tail; /* CPU only: next descriptor to reap */
} ring_t;

void ring_init(ring_t *r);
/* Fills the next descriptor and hands it to the device. false if all RING_LEN descriptors are in
 * flight or completed-but-not-yet-reaped. */
bool ring_submit(ring_t *r, uint32_t src, uint32_t len);
/* Takes the result of the OLDEST submitted job if the device has finished it. Results come out
 * in submission order. false if nothing is in flight or the oldest job isn't done. */
bool ring_reap(ring_t *r, uint32_t *result);
unsigned ring_in_flight(const ring_t *r); /* submitted and not yet reaped */

/* The device side (in the test) processes descriptors in index order: it waits for OWN_DEV,
 * computes result = src * 2 + len, then sets OWN_CPU with release ordering. */
#endif
