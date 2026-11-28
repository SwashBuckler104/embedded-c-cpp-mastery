#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>

#include "api.h"
#include "emb_test.h"

static triple_buf_t s_tb;
static atomic_bool s_done;
enum { PUBLISHES = 100000 };

static float checksum(const traj_t *t) {
    float s = 0.0f;
    for (int i = 0; i < 16; i++) {
        s += t->waypoints[i];
    }
    return s;
}

static void *planner(void *arg) {
    (void)arg;
    for (uint32_t k = 1; k <= PUBLISHES; k++) {
        traj_t *b = tb_back(&s_tb);
        for (int i = 0; i < 16; i++) {
            b->waypoints[i] = (float)(k % 1000u);
        }
        b->seq = k;
        tb_publish(&s_tb);
    }
    atomic_store(&s_done, true);
    return NULL;
}

TEST(single_threaded_latest_wins) {
    tb_init(&s_tb);
    bool fresh = true;
    CHECK_EQ(tb_read(&s_tb, &fresh)->seq, 0u);
    CHECK(!fresh);
    for (uint32_t k = 1; k <= 3; k++) {
        tb_back(&s_tb)->seq = k;
        tb_publish(&s_tb);
    }
    const traj_t *t = tb_read(&s_tb, &fresh);
    CHECK(fresh);
    CHECK_EQ(t->seq, 3u); /* intermediate versions are skipped */
    t = tb_read(&s_tb, &fresh);
    CHECK(!fresh);
    CHECK_EQ(t->seq, 3u);
}

TEST(controller_never_sees_torn_or_older_data) {
    tb_init(&s_tb);
    atomic_store(&s_done, false);
    pthread_t p;
    pthread_create(&p, NULL, planner, NULL);
    uint32_t last = 0;
    int torn = 0;
    int backwards = 0;
    bool finished = false;
    while (!finished) {
        finished = atomic_load(&s_done);
        bool fresh;
        const traj_t *t = tb_read(&s_tb, &fresh);
        if (t->seq != 0u) {
            torn += (checksum(t) != 16.0f * (float)(t->seq % 1000u));
        }
        backwards += (t->seq < last);
        last = t->seq;
    }
    pthread_join(p, NULL);
    bool fresh;
    CHECK_EQ(tb_read(&s_tb, &fresh)->seq, (uint32_t)PUBLISHES);
    CHECK_EQ(torn, 0);
    CHECK_EQ(backwards, 0);
}
