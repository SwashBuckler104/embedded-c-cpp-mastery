#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>

#include "api.h"
#include "emb_test.h"

/* ---- a step-by-step device for deterministic tests ---- */
static unsigned g_dev_index;
static bool device_step(ring_t *r) {
    desc_t *d = &r->d[g_dev_index % RING_LEN];
    if (atomic_load_explicit(&d->own, memory_order_acquire) != OWN_DEV) {
        return false;
    }
    d->result = d->src * 2u + d->len;
    atomic_store_explicit(&d->own, OWN_CPU, memory_order_release);
    g_dev_index++;
    return true;
}

TEST(submit_process_reap) {
    ring_t r;
    ring_init(&r);
    g_dev_index = 0;
    uint32_t res = 0;
    CHECK(!ring_reap(&r, &res)); /* nothing in flight */
    REQUIRE(ring_submit(&r, 10, 3));
    REQUIRE(ring_submit(&r, 20, 4));
    CHECK_EQ(ring_in_flight(&r), 2u);
    CHECK(!ring_reap(&r, &res)); /* submitted, not processed */
    CHECK(device_step(&r));
    REQUIRE(ring_reap(&r, &res));
    CHECK_EQ(res, 23u);
    CHECK(!ring_reap(&r, &res)); /* the second isn't done */
    CHECK(device_step(&r));
    REQUIRE(ring_reap(&r, &res));
    CHECK_EQ(res, 44u);
    CHECK_EQ(ring_in_flight(&r), 0u);
}

TEST(completed_but_unreaped_is_not_free) {
    ring_t r;
    ring_init(&r);
    g_dev_index = 0;
    for (uint32_t i = 0; i < RING_LEN; i++) {
        REQUIRE(ring_submit(&r, i, 0));
    }
    CHECK(!ring_submit(&r, 99, 0)); /* full */
    while (device_step(&r)) {
    }
    /* Every descriptor is OWN_CPU again, but no result has been read. */
    CHECK(!ring_submit(&r, 99, 0));
    uint32_t res = 0;
    REQUIRE(ring_reap(&r, &res));
    CHECK_EQ(res, 0u);
    CHECK(ring_submit(&r, 99, 1)); /* one slot freed */
    CHECK(!ring_submit(&r, 100, 0));
}

TEST(wraps_around_many_times) {
    ring_t r;
    ring_init(&r);
    g_dev_index = 0;
    unsigned wrong = 0, reaped = 0;
    for (uint32_t i = 0; i < 100; i++) {
        REQUIRE(ring_submit(&r, i, 1));
        if (i % 3u == 2u) {
            while (device_step(&r)) {
            }
            uint32_t res;
            while (ring_reap(&r, &res)) {
                if (res != reaped * 2u + 1u) {
                    wrong++;
                }
                reaped++;
            }
        }
    }
    CHECK_EQ(wrong, 0u);
    CHECK_EQ(reaped, 99u);
}

/* ---- the device as a thread ---- */
enum { JOBS = 20000 };
static ring_t s_r;
static atomic_bool s_stop;

static void *device(void *arg) {
    (void)arg;
    unsigned i = 0;
    while (!atomic_load(&s_stop)) {
        desc_t *d = &s_r.d[i % RING_LEN];
        if (atomic_load_explicit(&d->own, memory_order_acquire) != OWN_DEV) {
            sched_yield();
            continue;
        }
        d->result = d->src * 2u + d->len;
        atomic_store_explicit(&d->own, OWN_CPU, memory_order_release);
        i++;
    }
    return NULL;
}

TEST(concurrent_device) {
    ring_init(&s_r);
    pthread_t dev;
    pthread_create(&dev, NULL, device, NULL);
    uint32_t next_src = 0, reaped = 0;
    unsigned wrong = 0, idle = 0;
    while (reaped < JOBS && idle < 200000u) { /* idle: consecutive passes with no progress */
        bool progress = false;
        while (next_src < JOBS && ring_submit(&s_r, next_src, 5)) {
            next_src++;
            progress = true;
        }
        uint32_t res;
        while (ring_reap(&s_r, &res)) {
            if (res != reaped * 2u + 5u) {
                wrong++;
            }
            reaped++;
            progress = true;
        }
        if (progress) {
            idle = 0;
        } else {
            idle++;
            sched_yield();
        }
    }
    atomic_store(&s_stop, true);
    pthread_join(dev, NULL);
    CHECK_EQ(reaped, (uint32_t)JOBS);
    CHECK_EQ(wrong, 0u);
}
