#include <string.h>

#include "api.h"

static uint64_t valid_mask(size_t count) {
    return (count >= 64u) ? ~0ull : ((1ull << count) - 1ull);
}

bool hpool_init(hpool_t *p, void *mem, size_t mem_size, size_t block_size) {
    if (mem == NULL || block_size == 0u) {
        return false;
    }
    size_t count = mem_size / block_size;
    if (count > HPOOL_MAX_BLOCKS) {
        count = HPOOL_MAX_BLOCKS;
    }
    if (count == 0u) {
        return false;
    }
    p->start = mem;
    p->block_size = block_size;
    p->count = count;
    p->used = 0;
    return true;
}

void *hpool_alloc(hpool_t *p) {
    const uint64_t free_bits = ~p->used & valid_mask(p->count);
    if (free_bits == 0u) {
        return NULL; /* ctz(0) would be undefined */
    }
    const unsigned idx = (unsigned)__builtin_ctzll(free_bits);
    p->used |= 1ull << idx;
    return p->start + (size_t)idx * p->block_size;
}

pool_status_t hpool_free(hpool_t *p, void *blk) {
    if (blk == NULL) {
        return POOL_ERR_NULL;
    }
    const uintptr_t lo = (uintptr_t)p->start;
    const uintptr_t hi = lo + p->count * p->block_size;
    const uintptr_t a = (uintptr_t)blk;
    if (a < lo || a >= hi) {
        return POOL_ERR_FOREIGN;
    }
    if ((a - lo) % p->block_size != 0u) {
        return POOL_ERR_MISALIGNED;
    }
    const size_t idx = (a - lo) / p->block_size;
    const uint64_t bit = 1ull << idx;
    if ((p->used & bit) == 0u) {
        return POOL_ERR_DOUBLE_FREE;
    }
    memset(blk, HPOOL_POISON, p->block_size); /* stale readers now see 0xDD */
    p->used &= ~bit;
    return POOL_OK;
}

size_t hpool_in_use(const hpool_t *p) { return (size_t)__builtin_popcountll(p->used); }
