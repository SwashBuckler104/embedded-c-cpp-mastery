#include "api.h"

bool slab_init(slab_t *s, void *mem, size_t mem_size, const size_t counts[SLAB_CLASSES]) {
    (void)s;
    (void)mem;
    (void)mem_size;
    (void)counts;
    return false; /* TODO */
}

void *slab_alloc(slab_t *s, size_t size) {
    (void)s;
    (void)size;
    return NULL; /* TODO */
}

bool slab_free(slab_t *s, void *p) {
    (void)s;
    (void)p;
    return false; /* TODO */
}

size_t slab_free_count(const slab_t *s, unsigned cls) {
    (void)s;
    (void)cls;
    return 0; /* TODO */
}
