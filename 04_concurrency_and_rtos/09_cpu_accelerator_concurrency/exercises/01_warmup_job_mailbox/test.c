#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>

#include "api.h"
#include "emb_test.h"

TEST(state_machine_single_threaded) {
    mailbox_t m;
    mb_init(&m);
    const uint32_t a[4] = {1, 2, 3, 4};
    uint32_t got[4] = {0, 0, 0, 0};
    uint32_t r = 0;
    CHECK(!cpu_collect(&m, &r));
    CHECK(!dev_take(&m, got));
    REQUIRE(cpu_submit(&m, a));
    CHECK(!cpu_submit(&m, a)); /* busy */
    REQUIRE(dev_take(&m, got));
    CHECK_EQ(got[3], 4u);
    CHECK_EQ(atomic_load(&m.state), (unsigned)MB_RUNNING);
    CHECK(!cpu_collect(&m, &r)); /* not done yet */
    dev_complete(&m, 99);
    REQUIRE(cpu_collect(&m, &r));
    CHECK_EQ(r, 99u);
    CHECK_EQ(atomic_load(&m.state), (unsigned)MB_EMPTY);
}

/* ---- the device as a thread: sums its four arguments ---- */
enum { JOBS = 20000 };
static mailbox_t s_m;
static atomic_bool s_stop;

static void *device(void *arg) {
    (void)arg;
    uint32_t a[4];
    while (!atomic_load(&s_stop)) {
        if (dev_take(&s_m, a)) {
            dev_complete(&s_m, a[0] + a[1] + a[2] + a[3]);
        } else {
            sched_yield();
        }
    }
    return NULL;
}

TEST(many_jobs_through_one_mailbox) {
    mb_init(&s_m);
    pthread_t dev;
    pthread_create(&dev, NULL, device, NULL);
    unsigned wrong = 0, done = 0;
    for (uint32_t j = 0; j < JOBS; j++) {
        const uint32_t a[4] = {j, j * 2u, j * 3u, 7u};
        unsigned spins = 0;
        while (!cpu_submit(&s_m, a) && ++spins < 2000000u) {
            sched_yield();
        }
        uint32_t r = 0;
        spins = 0;
        while (!cpu_collect(&s_m, &r) && ++spins < 2000000u) {
            sched_yield();
        }
        if (spins >= 2000000u) {
            break; /* a broken mailbox: fail instead of hanging */
        }
        if (r != j * 6u + 7u) {
            wrong++;
        }
        done++;
    }
    atomic_store(&s_stop, true);
    pthread_join(dev, NULL);
    CHECK_EQ(done, (unsigned)JOBS);
    CHECK_EQ(wrong, 0u);
}
