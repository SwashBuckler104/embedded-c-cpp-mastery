#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>

#include "api.h"
#include "emb_test.h"

TEST(basic_ordering) {
    timeline_t t;
    tl_init(&t, 0);
    const uint32_t a = tl_next(&t), b = tl_next(&t);
    CHECK_EQ(a, 1u);
    CHECK_EQ(b, 2u);
    CHECK_EQ(tl_pending(&t), 2u);
    CHECK(tl_signaled(&t, 0)); /* the start value counts as done */
    CHECK(!tl_signaled(&t, a));
    tl_signal(&t, a);
    CHECK(tl_signaled(&t, a));
    CHECK(!tl_signaled(&t, b));
    CHECK_EQ(tl_pending(&t), 1u);
    tl_signal(&t, b);
    CHECK(tl_signaled(&t, a)); /* earlier fences stay signalled */
    CHECK(tl_wait(&t, b, 0));
}

TEST(across_the_wrap) {
    timeline_t t;
    tl_init(&t, 0xFFFFFFFEu);
    const uint32_t f1 = tl_next(&t), f2 = tl_next(&t), f3 = tl_next(&t);
    CHECK_EQ(f1, 0xFFFFFFFFu);
    CHECK_EQ(f2, 0u);
    CHECK_EQ(f3, 1u);
    CHECK_EQ(tl_pending(&t), 3u);
    tl_signal(&t, f1);
    CHECK(tl_signaled(&t, f1));
    CHECK(!tl_signaled(&t, f2));
    tl_signal(&t, f2); /* completed is now 0 */
    CHECK(tl_signaled(&t, f1)); /* 0xFFFFFFFF is before 0 */
    CHECK(tl_signaled(&t, f2));
    CHECK(!tl_signaled(&t, f3));
    CHECK_EQ(tl_pending(&t), 1u);
    CHECK(!tl_wait(&t, f3, 10)); /* times out */
}

/* ---- the device as a thread, starting just before the wrap ---- */
enum { SLOTS = 8, JOBS = 20000 };
static timeline_t s_t;
static uint32_t s_in[SLOTS], s_out[SLOTS];
static atomic_uint s_doorbell; /* last fence the CPU submitted */
static atomic_bool s_stop;

static void *device(void *arg) {
    uint32_t next = (uint32_t)(uintptr_t)arg + 1u;
    while (!atomic_load(&s_stop)) {
        const uint32_t bell = atomic_load_explicit(&s_doorbell, memory_order_acquire);
        if (((bell - next) & 0x80000000u) != 0u) { /* next not submitted yet */
            sched_yield();
            continue;
        }
        s_out[next % SLOTS] = s_in[next % SLOTS] * 3u + 1u;
        tl_signal(&s_t, next);
        next++;
    }
    return NULL;
}

TEST(device_thread_through_the_wrap) {
    const uint32_t start = 0xFFFFFFFFu - JOBS / 2u;
    tl_init(&s_t, start);
    atomic_store(&s_doorbell, start);
    pthread_t dev;
    pthread_create(&dev, NULL, device, (void *)(uintptr_t)start);
    unsigned wrong = 0, timeouts = 0;
    uint32_t oldest = start + 1u;
    for (unsigned j = 0; j < JOBS && timeouts == 0; j++) {
        if (tl_pending(&s_t) >= SLOTS || (start + 1u + j) - oldest >= SLOTS) {
            /* reuse a slot only after its job's result has been read */
            if (!tl_wait(&s_t, oldest, 2000000u)) {
                timeouts++;
                break;
            }
            if (s_out[oldest % SLOTS] != s_in[oldest % SLOTS] * 3u + 1u) {
                wrong++;
            }
            oldest++;
        }
        const uint32_t f = tl_next(&s_t);
        s_in[f % SLOTS] = j;
        atomic_store_explicit(&s_doorbell, f, memory_order_release);
    }
    atomic_store(&s_stop, true);
    pthread_join(dev, NULL);
    CHECK_EQ(timeouts, 0u);
    CHECK_EQ(wrong, 0u);
    CHECK(tl_signaled(&s_t, start + 1u + JOBS / 2u)); /* a fence past the wrap */
}
