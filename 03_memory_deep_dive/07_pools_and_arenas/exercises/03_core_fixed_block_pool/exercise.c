#include "api.h"

bool pool_init(pool_t *p, void *mem, size_t mem_size, size_t block_size) {
    (void)p;
    (void)mem;
    (void)mem_size;
    (void)block_size;
    return false; /* TODO */
}

void *pool_alloc(pool_t *p) {
    (void)p;
    return NULL; /* TODO */
}

void pool_free(pool_t *p, void *blk) {
    (void)p;
    (void)blk; /* TODO */
}

size_t pool_free_count(const pool_t *p) {
    (void)p;
    return 0; /* TODO */
}
