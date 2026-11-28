#include "api.h"

void sb_init(shared_buf_t *b, void (*destroy)(shared_buf_t *)) {
    atomic_init(&b->refs, 1u);
    b->destroy = destroy;
}

void sb_retain(shared_buf_t *b) {
    /* We already own a reference, so nothing needs ordering. */
    atomic_fetch_add_explicit(&b->refs, 1u, memory_order_relaxed);
}

void sb_release(shared_buf_t *b) {
    /* acq_rel: the release half publishes our writes to the buffer; the acquire
     * half (which matters only for the last owner) makes every other owner's
     * writes visible before the buffer is torn down. The classic alternative,
     * a release decrement plus atomic_thread_fence(acquire) in the last owner,
     * is equivalent, but ThreadSanitizer doesn't model standalone fences and
     * would report a false race. */
    if (atomic_fetch_sub_explicit(&b->refs, 1u, memory_order_acq_rel) == 1u) {
        b->destroy(b);
    }
}
