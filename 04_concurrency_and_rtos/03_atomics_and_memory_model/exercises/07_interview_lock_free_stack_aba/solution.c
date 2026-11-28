#include "api.h"

static uint64_t make(uint32_t idx, uint32_t tag) { return ((uint64_t)tag << 32) | idx; }
static uint32_t index_of(uint64_t w) { return (uint32_t)(w & 0xFFFFFFFFu); }
static uint32_t tag_of(uint64_t w) { return (uint32_t)(w >> 32); }

void lfs_init(lfstack_t *s) {
    atomic_init(&s->head, make(LFS_NIL, 0u));
    for (uint32_t i = 0; i < LFS_CAP; i++) {
        atomic_init(&s->next[i], LFS_NIL);
    }
}

void lfs_push(lfstack_t *s, uint32_t idx) {
    uint64_t old = atomic_load_explicit(&s->head, memory_order_relaxed);
    uint64_t desired;
    do {
        atomic_store_explicit(&s->next[idx], index_of(old), memory_order_relaxed);
        desired = make(idx, tag_of(old) + 1u);
        /* release: the node's contents (and next[idx]) are visible to whoever pops it */
    } while (!atomic_compare_exchange_weak_explicit(&s->head, &old, desired, memory_order_release,
                                                    memory_order_relaxed));
}

bool lfs_pop(lfstack_t *s, uint32_t *idx) {
    uint64_t old = atomic_load_explicit(&s->head, memory_order_acquire);
    for (;;) {
        const uint32_t top = index_of(old);
        if (top == LFS_NIL) {
            return false;
        }
        const uint32_t nxt = atomic_load_explicit(&s->next[top], memory_order_relaxed);
        /* If top was popped and re-pushed meanwhile, the tag changed and this fails. */
        if (atomic_compare_exchange_weak_explicit(&s->head, &old, make(nxt, tag_of(old) + 1u),
                                                  memory_order_acq_rel, memory_order_acquire)) {
            *idx = top;
            return true;
        }
    }
}

uint32_t lfs_tag(const lfstack_t *s) {
    return tag_of(atomic_load_explicit(&s->head, memory_order_acquire));
}
