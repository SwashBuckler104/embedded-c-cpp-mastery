#include "api.h"

/* In firmware these calls come from different contexts (camera DMA interrupt, a task, the
 * accelerator's completion interrupt), so each body would run inside a short critical section
 * (interrupts masked) or behind a mutex. The state machine itself is the point here. */

void pool_init(frame_pool_t *p) {
    for (int i = 0; i < NBUF; i++) {
        p->state[i] = BUF_FREE;
        p->seq[i] = 0;
    }
    p->next_seq = 0;
    p->dropped = 0;
}

static int oldest_ready(const frame_pool_t *p) {
    int best = -1;
    for (int i = 0; i < NBUF; i++) {
        /* Compare by distance from next_seq so the order survives sequence wraparound. */
        if (p->state[i] == BUF_READY &&
            (best < 0 || p->next_seq - p->seq[i] > p->next_seq - p->seq[best])) {
            best = i;
        }
    }
    return best;
}

int pool_camera_acquire(frame_pool_t *p) {
    for (int i = 0; i < NBUF; i++) {
        if (p->state[i] == BUF_FREE) {
            p->state[i] = BUF_CAMERA;
            return i;
        }
    }
    /* Never stall the camera: a stale frame is worth less than the next one. */
    const int victim = oldest_ready(p);
    if (victim >= 0) {
        p->state[victim] = BUF_CAMERA;
        p->dropped++;
    }
    return victim;
}

static bool move(frame_pool_t *p, int id, buf_state_t from, buf_state_t to) {
    if (id < 0 || id >= NBUF || p->state[id] != from) {
        return false; /* a double release or a stale id: refuse, don't corrupt */
    }
    p->state[id] = to;
    return true;
}

bool pool_camera_done(frame_pool_t *p, int id) {
    if (!move(p, id, BUF_CAMERA, BUF_READY)) {
        return false;
    }
    p->seq[id] = p->next_seq++;
    return true;
}

int pool_cpu_take(frame_pool_t *p) {
    const int id = oldest_ready(p);
    if (id >= 0) {
        p->state[id] = BUF_CPU;
    }
    return id;
}

bool pool_cpu_done(frame_pool_t *p, int id) { return move(p, id, BUF_CPU, BUF_ACCEL); }

bool pool_accel_done(frame_pool_t *p, int id) { return move(p, id, BUF_ACCEL, BUF_FREE); }

unsigned pool_count(const frame_pool_t *p, buf_state_t s) {
    unsigned n = 0;
    for (int i = 0; i < NBUF; i++) {
        n += p->state[i] == s ? 1u : 0u;
    }
    return n;
}
