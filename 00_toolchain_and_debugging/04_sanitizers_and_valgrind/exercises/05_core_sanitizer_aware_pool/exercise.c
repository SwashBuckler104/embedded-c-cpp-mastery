#include <string.h>

#include "api.h"

void pool_init(pool_t *p) {
    /* TODO: flags, fill pattern, poisoning */
    memset(p->allocated, 0, sizeof p->allocated);
    p->bad_frees = 0;
}

void *pool_alloc(pool_t *p) {
    /* TODO */
    (void)p;
    return NULL;
}

bool pool_free(pool_t *p, void *blk) {
    /* TODO */
    (void)p;
    (void)blk;
    return false;
}

size_t pool_available(const pool_t *p) {
    /* TODO */
    (void)p;
    return 0;
}
