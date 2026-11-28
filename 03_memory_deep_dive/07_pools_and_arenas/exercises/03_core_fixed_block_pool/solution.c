#include <stdalign.h>
#include <string.h>

#include "api.h"

bool pool_init(pool_t *p, void *mem, size_t mem_size, size_t block_size) {
    size_t bs = block_size < sizeof(void *) ? sizeof(void *) : block_size;
    bs = (bs + alignof(void *) - 1u) & ~(alignof(void *) - 1u);
    const size_t count = mem_size / bs;
    if (mem == NULL || count == 0u) {
        return false;
    }
    uint8_t *base = mem;
    for (size_t i = 0; i < count; i++) {
        void *next = (i + 1u < count) ? (void *)(base + (i + 1u) * bs) : NULL;
        memcpy(base + i * bs, &next, sizeof next); /* link block i -> i+1 */
    }
    p->free_head = base;
    p->block_size = bs;
    p->count = count;
    p->free_count = count;
    p->start = base;
    p->end = base + count * bs;
    return true;
}

void *pool_alloc(pool_t *p) {
    void *blk = p->free_head;
    if (blk == NULL) {
        return NULL;
    }
    memcpy(&p->free_head, blk, sizeof p->free_head); /* head = blk->next */
    p->free_count--;
    return blk;
}

void pool_free(pool_t *p, void *blk) {
    if (blk == NULL) {
        return;
    }
    memcpy(blk, &p->free_head, sizeof p->free_head); /* blk->next = head */
    p->free_head = blk;
    p->free_count++;
}

size_t pool_free_count(const pool_t *p) { return p->free_count; }
