#include "api.h"

void seqlock_init(seqlock_pose_t *s) {
    atomic_init(&s->seq, 0u);
    atomic_init(&s->x_mm, 0);
    atomic_init(&s->y_mm, 0);
    atomic_init(&s->yaw_mrad, 0);
    atomic_init(&s->stamp, 0u);
}

void pose_write(seqlock_pose_t *s, const pose_t *p) {
    const unsigned seq = atomic_load_explicit(&s->seq, memory_order_relaxed);
    atomic_store_explicit(&s->seq, seq + 1u, memory_order_relaxed); /* odd: writing */
    atomic_thread_fence(memory_order_release); /* field stores stay after the odd seq */
    atomic_store_explicit(&s->x_mm, p->x_mm, memory_order_relaxed);
    atomic_store_explicit(&s->y_mm, p->y_mm, memory_order_relaxed);
    atomic_store_explicit(&s->yaw_mrad, p->yaw_mrad, memory_order_relaxed);
    atomic_store_explicit(&s->stamp, p->stamp, memory_order_relaxed);
    atomic_store_explicit(&s->seq, seq + 2u, memory_order_release); /* even: stable */
}

void pose_read(seqlock_pose_t *s, pose_t *out) {
    unsigned s1;
    unsigned s2;
    do {
        do {
            s1 = atomic_load_explicit(&s->seq, memory_order_acquire);
        } while ((s1 & 1u) != 0u); /* a write is in progress */
        out->x_mm = atomic_load_explicit(&s->x_mm, memory_order_relaxed);
        out->y_mm = atomic_load_explicit(&s->y_mm, memory_order_relaxed);
        out->yaw_mrad = atomic_load_explicit(&s->yaw_mrad, memory_order_relaxed);
        out->stamp = atomic_load_explicit(&s->stamp, memory_order_relaxed);
        atomic_thread_fence(memory_order_acquire); /* field loads stay before the re-check */
        s2 = atomic_load_explicit(&s->seq, memory_order_relaxed);
    } while (s1 != s2); /* a write overlapped: retry */
}
