#include "api.h"

void sb_init(shared_buf_t *b, void (*destroy)(shared_buf_t *)) {
    atomic_init(&b->refs, 1u);
    b->destroy = destroy;
}

void sb_retain(shared_buf_t *b) {
    atomic_fetch_add_explicit(&b->refs, 1u, memory_order_relaxed);
}

void sb_release(shared_buf_t *b) {
    /* TODO: check-then-act race (two threads can both see 1) and no ordering */
    if (atomic_load_explicit(&b->refs, memory_order_relaxed) == 1u) {
        b->destroy(b);
    } else {
        atomic_fetch_sub_explicit(&b->refs, 1u, memory_order_relaxed);
    }
}
