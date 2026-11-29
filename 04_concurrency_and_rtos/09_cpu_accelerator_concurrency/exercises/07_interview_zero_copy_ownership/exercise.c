#include "api.h"

void pool_init(frame_pool_t *p) {
    for (int i = 0; i < NBUF; i++) {
        p->state[i] = BUF_FREE;
        p->seq[i] = 0;
    }
    p->next_seq = 0;
    p->dropped = 0;
}

int pool_camera_acquire(frame_pool_t *p) {
    /* TODO */
    (void)p;
    return -1;
}

bool pool_camera_done(frame_pool_t *p, int id) {
    /* TODO */
    (void)p;
    (void)id;
    return false;
}

int pool_cpu_take(frame_pool_t *p) {
    /* TODO */
    (void)p;
    return -1;
}

bool pool_cpu_done(frame_pool_t *p, int id) {
    /* TODO */
    (void)p;
    (void)id;
    return false;
}

bool pool_accel_done(frame_pool_t *p, int id) {
    /* TODO */
    (void)p;
    (void)id;
    return false;
}

unsigned pool_count(const frame_pool_t *p, buf_state_t s) {
    unsigned n = 0;
    for (int i = 0; i < NBUF; i++) {
        n += p->state[i] == s ? 1u : 0u;
    }
    return n;
}
