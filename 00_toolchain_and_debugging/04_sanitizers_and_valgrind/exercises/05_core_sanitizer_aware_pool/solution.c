#include <string.h>

#include "api.h"

void pool_init(pool_t *p) {
    memset(p->allocated, 0, sizeof p->allocated);
    p->bad_frees = 0;
    POOL_UNPOISON(p->arena, sizeof p->arena); /* re-init: it may still be poisoned */
    memset(p->arena, 0xDD, sizeof p->arena);
    POOL_POISON(p->arena, sizeof p->arena); /* free blocks and redzones */
}

void *pool_alloc(pool_t *p) {
    for (size_t i = 0; i < POOL_BLOCKS; i++) {
        if (!p->allocated[i]) {
            uint8_t *b = p->arena + i * POOL_STRIDE;
            p->allocated[i] = true;
            POOL_UNPOISON(b, POOL_BLOCK_SIZE); /* the redzone stays poisoned */
            memset(b, 0xCD, POOL_BLOCK_SIZE);
            return b;
        }
    }
    return NULL;
}

bool pool_free(pool_t *p, void *blk) {
    uintptr_t a = (uintptr_t)blk;
    uintptr_t lo = (uintptr_t)p->arena;
    if (blk == NULL || a < lo || a >= lo + sizeof p->arena || (a - lo) % POOL_STRIDE != 0) {
        p->bad_frees++; /* not the start of one of our blocks */
        return false;
    }
    size_t i = (a - lo) / POOL_STRIDE;
    if (!p->allocated[i]) {
        p->bad_frees++; /* double free */
        return false;
    }
    p->allocated[i] = false;
    memset(blk, 0xDD, POOL_BLOCK_SIZE); /* fill first... */
    POOL_POISON(blk, POOL_BLOCK_SIZE);  /* ...then poison */
    return true;
}

size_t pool_available(const pool_t *p) {
    size_t n = 0;
    for (size_t i = 0; i < POOL_BLOCKS; i++) {
        n += p->allocated[i] ? 0u : 1u;
    }
    return n;
}
