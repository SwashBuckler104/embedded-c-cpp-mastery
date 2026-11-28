#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>

#include "api.h"
#include "emb_test.h"

enum { UPDATES = 300000 };
static seqlock_pose_t s_pose;
static atomic_bool s_stop;

static void *estimator(void *arg) {
    (void)arg;
    for (uint32_t k = 1; k <= UPDATES; k++) {
        const pose_t p = {(int32_t)k, 2 * (int32_t)k, -(int32_t)k, k};
        pose_write(&s_pose, &p);
    }
    atomic_store(&s_stop, true);
    return NULL;
}

typedef struct {
    int torn;
    int backwards;
    uint32_t last;
} reader_result_t;

static void *controller(void *arg) {
    reader_result_t *r = arg;
    uint32_t last = 0;
    while (!atomic_load(&s_stop)) {
        pose_t p;
        pose_read(&s_pose, &p);
        r->torn += (p.x_mm != (int32_t)p.stamp || p.y_mm != 2 * (int32_t)p.stamp ||
                    p.yaw_mrad != -(int32_t)p.stamp);
        r->backwards += (p.stamp < last);
        last = p.stamp;
    }
    r->last = last;
    return NULL;
}

TEST(snapshots_are_consistent_and_monotonic) {
    seqlock_init(&s_pose);
    reader_result_t res[3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
    pthread_t w;
    pthread_t r[3];
    for (int i = 0; i < 3; i++) {
        pthread_create(&r[i], NULL, controller, &res[i]);
    }
    pthread_create(&w, NULL, estimator, NULL);
    pthread_join(w, NULL);
    for (int i = 0; i < 3; i++) {
        pthread_join(r[i], NULL);
        CHECK_EQ(res[i].torn, 0);
        CHECK_EQ(res[i].backwards, 0);
    }
    pose_t final;
    pose_read(&s_pose, &final);
    CHECK_EQ(final.stamp, UPDATES);
    CHECK_EQ(atomic_load(&s_pose.seq) % 2u, 0u);
    CHECK_EQ(atomic_load(&s_pose.seq), 2u * UPDATES); /* the protocol ran on every write */
}
