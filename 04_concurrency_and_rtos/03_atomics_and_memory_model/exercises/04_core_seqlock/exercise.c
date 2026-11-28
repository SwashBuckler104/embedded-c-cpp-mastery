#include "api.h"

void seqlock_init(seqlock_pose_t *s) {
    atomic_init(&s->seq, 0u);
    atomic_init(&s->x_mm, 0);
    atomic_init(&s->y_mm, 0);
    atomic_init(&s->yaw_mrad, 0);
    atomic_init(&s->stamp, 0u);
}

/* TODO: add the sequence protocol. Without it readers can mix two updates. */
void pose_write(seqlock_pose_t *s, const pose_t *p) {
    atomic_store_explicit(&s->x_mm, p->x_mm, memory_order_relaxed);
    atomic_store_explicit(&s->y_mm, p->y_mm, memory_order_relaxed);
    atomic_store_explicit(&s->yaw_mrad, p->yaw_mrad, memory_order_relaxed);
    atomic_store_explicit(&s->stamp, p->stamp, memory_order_relaxed);
}

void pose_read(seqlock_pose_t *s, pose_t *out) {
    out->x_mm = atomic_load_explicit(&s->x_mm, memory_order_relaxed);
    out->y_mm = atomic_load_explicit(&s->y_mm, memory_order_relaxed);
    out->yaw_mrad = atomic_load_explicit(&s->yaw_mrad, memory_order_relaxed);
    out->stamp = atomic_load_explicit(&s->stamp, memory_order_relaxed);
}
