/*
 * A descriptor ring shared by the CPU and a DMA engine or accelerator: the
 * shape of almost every network controller, DMA controller and accelerator
 * command queue. Ownership of each descriptor passes back and forth through
 * one field, written last and read first.
 *
 *          CPU fills            device processes        CPU reaps
 *   desc: [src len ... OWN=0] ─► [ ... OWN=DEV ] ─────► [result ... OWN=CPU, DONE]
 *                         │                   │                      │
 *            fields first, then         device reads OWN       CPU reads OWN
 *            OWN with RELEASE           with ACQUIRE, writes   with ACQUIRE, then
 *            (on hardware: DMB, or      result, then OWN=CPU   the result
 *            a write-back of the        with RELEASE
 *            descriptor's cache line)
 *
 * The device is a thread here; on hardware the release/acquire pairs become
 * barriers (03/09) and cache maintenance (03/08) around the same protocol.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

enum { RING = 8, JOBS = 2000, PAYLOAD = 16 };
enum { OWN_CPU = 0, OWN_DEV = 1 };

typedef struct {
    uint8_t data[PAYLOAD]; /* input, written by the CPU */
    uint32_t len;
    uint32_t result;       /* output, written by the device */
    atomic_uint own;       /* the hand-off: written last, read first */
} desc_t;

static desc_t s_ring[RING];
static atomic_bool s_stop;

static void *device(void *arg) {
    (void)arg;
    unsigned i = 0;
    while (!atomic_load_explicit(&s_stop, memory_order_relaxed)) {
        desc_t *d = &s_ring[i % RING];
        if (atomic_load_explicit(&d->own, memory_order_acquire) != OWN_DEV) {
            sched_yield(); /* nothing queued: a real engine idles until the doorbell */
            continue;
        }
        uint32_t sum = 0;
        for (uint32_t k = 0; k < d->len; k++) {
            sum = sum * 31u + d->data[k];
        }
        d->result = sum;
        atomic_store_explicit(&d->own, OWN_CPU, memory_order_release);
        i++;
    }
    return NULL;
}

static uint32_t expected(unsigned job) {
    uint32_t sum = 0;
    for (uint32_t k = 0; k < PAYLOAD; k++) {
        sum = sum * 31u + (uint8_t)(job + k);
    }
    return sum;
}

TEST(jobs_flow_through_the_ring_in_order) {
    pthread_t dev;
    pthread_create(&dev, NULL, device, NULL);
    unsigned submitted = 0, reaped = 0, wrong = 0;
    while (reaped < JOBS) {
        /* Submit while there's a free descriptor (owned by the CPU and already reaped). */
        while (submitted < JOBS && submitted - reaped < RING) {
            desc_t *d = &s_ring[submitted % RING];
            for (uint32_t k = 0; k < PAYLOAD; k++) {
                d->data[k] = (uint8_t)(submitted + k);
            }
            d->len = PAYLOAD;
            atomic_store_explicit(&d->own, OWN_DEV, memory_order_release); /* hand it over */
            submitted++;
        }
        /* Reap in order. */
        desc_t *d = &s_ring[reaped % RING];
        if (atomic_load_explicit(&d->own, memory_order_acquire) == OWN_CPU) {
            if (d->result != expected(reaped)) {
                wrong++;
            }
            reaped++;
        } else {
            sched_yield();
        }
    }
    atomic_store(&s_stop, true);
    pthread_join(dev, NULL);
    CHECK_EQ(reaped, (unsigned)JOBS);
    CHECK_EQ(wrong, 0u);
}
