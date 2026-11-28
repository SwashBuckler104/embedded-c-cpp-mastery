#include "api.h"

bool hpool_init(hpool_t *p, void *mem, size_t mem_size, size_t block_size) {
    (void)p;
    (void)mem;
    (void)mem_size;
    (void)block_size;
    return false; /* TODO */
}

void *hpool_alloc(hpool_t *p) {
    (void)p;
    return NULL; /* TODO */
}

pool_status_t hpool_free(hpool_t *p, void *blk) {
    (void)p;
    (void)blk;
    return POOL_OK; /* TODO: validate! */
}

size_t hpool_in_use(const hpool_t *p) {
    (void)p;
    return 0; /* TODO */
}
