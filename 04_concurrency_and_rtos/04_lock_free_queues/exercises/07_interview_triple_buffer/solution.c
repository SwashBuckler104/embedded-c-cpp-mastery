#include "api.h"

#define TB_FRESH 4u
#define TB_INDEX 3u

void tb_init(triple_buf_t *t) {
    t->back = 0;
    atomic_init(&t->middle, 1u);
    t->front = 2;
    t->slot[0].seq = t->slot[1].seq = t->slot[2].seq = 0;
}

traj_t *tb_back(triple_buf_t *t) { return &t->slot[t->back]; }

void tb_publish(triple_buf_t *t) {
    /* Hand our freshly written back slot over as "middle"; take the old middle
     * (the reader isn't using it) as the next back slot. acq_rel: release
     * publishes our writes; acquire makes the reader's earlier use of the
     * returned slot happen-before our next writes into it. */
    const unsigned old = atomic_exchange_explicit(&t->middle, t->back | TB_FRESH,
                                                  memory_order_acq_rel);
    t->back = old & TB_INDEX;
}

const traj_t *tb_read(triple_buf_t *t, bool *fresh) {
    *fresh = false;
    if ((atomic_load_explicit(&t->middle, memory_order_relaxed) & TB_FRESH) != 0u) {
        /* Swap our front with the latest middle; acquire sees the writer's contents. */
        const unsigned old = atomic_exchange_explicit(&t->middle, t->front, memory_order_acq_rel);
        t->front = old & TB_INDEX;
        *fresh = true;
    }
    return &t->slot[t->front];
}
