#include "api.h"

void lfs_init(lfstack_t *s) {
    atomic_init(&s->head, (uint64_t)LFS_NIL);
    for (uint32_t i = 0; i < LFS_CAP; i++) {
        atomic_init(&s->next[i], LFS_NIL);
    }
}

/* TODO: no tag, so this has the ABA problem described in the README. */
void lfs_push(lfstack_t *s, uint32_t idx) {
    uint64_t old = atomic_load(&s->head);
    do {
        atomic_store_explicit(&s->next[idx], (uint32_t)old, memory_order_relaxed);
    } while (!atomic_compare_exchange_weak(&s->head, &old, (uint64_t)idx));
}

bool lfs_pop(lfstack_t *s, uint32_t *idx) {
    uint64_t old = atomic_load(&s->head);
    for (;;) {
        const uint32_t top = (uint32_t)old;
        if (top == LFS_NIL) {
            return false;
        }
        const uint32_t nxt = atomic_load_explicit(&s->next[top], memory_order_relaxed);
        if (atomic_compare_exchange_weak(&s->head, &old, (uint64_t)nxt)) {
            *idx = top;
            return true;
        }
    }
}

uint32_t lfs_tag(const lfstack_t *s) {
    (void)s;
    return 0; /* TODO */
}
