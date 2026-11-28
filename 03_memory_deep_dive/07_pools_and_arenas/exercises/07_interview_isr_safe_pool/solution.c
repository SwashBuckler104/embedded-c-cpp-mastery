#include <stdalign.h>
#include <string.h>

#include "api.h"

bool ipool_init(ipool_t *p, void *mem, size_t mem_size, size_t block_size, const crit_ops_t *ops) {
    size_t bs = block_size < sizeof(void *) ? sizeof(void *) : block_size;
    bs = (bs + alignof(void *) - 1u) & ~(alignof(void *) - 1u);
    const size_t count = mem_size / bs;
    if (mem == NULL || ops == NULL || count == 0u) {
        return false;
    }
    uint8_t *base = mem;
    for (size_t i = 0; i < count; i++) {
        void *next = (i + 1u < count) ? (void *)(base + (i + 1u) * bs) : NULL;
        memcpy(base + i * bs, &next, sizeof next);
    }
    p->head = base;
    p->block_size = bs;
    p->free_count = count;
    p->ops = ops;
    return true;
}

void *ipool_alloc(ipool_t *p) {
    const uint32_t saved = p->ops->enter(); /* nothing else may touch the list now */
    void *blk = p->head;
    if (blk != NULL) {
        memcpy(&p->head, blk, sizeof p->head);
        p->free_count--;
    }
    p->ops->exit(saved);                    /* restore, don't blindly enable */
    return blk;
}

void ipool_free(ipool_t *p, void *blk) {
    if (blk == NULL) {
        return;
    }
    const uint32_t saved = p->ops->enter();
    memcpy(blk, &p->head, sizeof p->head);
    p->head = blk;
    p->free_count++;
    p->ops->exit(saved);
}

size_t ipool_free_count(const ipool_t *p) {
    /* A single aligned word read; callers use it for diagnostics only. */
    const uint32_t saved = p->ops->enter();
    const size_t n = p->free_count;
    p->ops->exit(saved);
    return n;
}
