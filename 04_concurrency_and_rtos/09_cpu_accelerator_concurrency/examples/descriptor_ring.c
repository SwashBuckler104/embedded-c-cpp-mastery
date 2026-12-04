/*
 * descriptor_ring.c - the CPU and a device hand job descriptors back and forth
 *
 * A descriptor is a small struct in shared memory describing one job: input, length,
 * result. Network controllers, DMA controllers and accelerator command queues all use a
 * ring of them. Who may touch a descriptor is decided by one field, `own`, which is
 * always written LAST and read FIRST:
 *
 *   CPU fills data, len  -->  own = DEV (release)  -->  device sees own == DEV (acquire)
 *   device writes result -->  own = CPU (release)  -->  CPU sees own == CPU (acquire),
 *                                                       then reads the result
 *
 * Here the device is a thread. On real hardware the release/acquire pairs become memory
 * barriers and cache maintenance (module 03, the barriers and cache topics) around the
 * same protocol.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread descriptor_ring.c -o descriptor_ring && ./descriptor_ring
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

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

int main(void) {
    printf("--- 1. 2000 jobs flow through an 8-entry ring ---\n");
    pthread_t dev;
    if (pthread_create(&dev, NULL, device, NULL) != 0) {
        printf("pthread_create failed\n");
        return 1;
    }
    unsigned submitted = 0;
    unsigned reaped = 0;
    unsigned wrong = 0;
    while (reaped < JOBS) {
        /* Submit while a descriptor is free (owned by the CPU and already reaped). */
        while (submitted < JOBS && submitted - reaped < RING) {
            desc_t *d = &s_ring[submitted % RING];
            for (uint32_t k = 0; k < PAYLOAD; k++) {
                d->data[k] = (uint8_t)(submitted + k);
            }
            d->len = PAYLOAD;
            atomic_store_explicit(&d->own, OWN_DEV, memory_order_release); /* hand it over */
            submitted++;
        }
        /* Reap the oldest one, in order. */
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
    printf("reaped %u jobs, %u wrong results  (each result read after own == CPU)\n", reaped,
           wrong);

    printf("\n--- 2. The ring never holds more than its size ---\n");
    printf("at most %d jobs were in flight  (the CPU waits for a free descriptor)\n", RING);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. 2000 jobs flow through an 8-entry ring ---
 *   reaped 2000 jobs, 0 wrong results  (each result read after own == CPU)
 *
 *   --- 2. The ring never holds more than its size ---
 *   at most 8 jobs were in flight  (the CPU waits for a free descriptor)
 */
