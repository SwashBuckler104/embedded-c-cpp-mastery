#include "api.h"

void tb_init(triple_buf_t *t) {
    t->back = 0;
    atomic_init(&t->middle, 1u);
    t->front = 2;
    t->slot[0].seq = t->slot[1].seq = t->slot[2].seq = 0;
}

traj_t *tb_back(triple_buf_t *t) { return &t->slot[t->back]; }

void tb_publish(triple_buf_t *t) { (void)t; /* TODO */ }

const traj_t *tb_read(triple_buf_t *t, bool *fresh) {
    *fresh = false; /* TODO */
    return &t->slot[t->front];
}
