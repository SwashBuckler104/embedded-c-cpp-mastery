#include "api.h"

void arena_init(arena_t *a, void *mem, size_t cap) {
    a->base = mem;
    a->cap = cap;
    a->used = 0;
}

void *arena_alloc(arena_t *a, size_t size, size_t align) {
    (void)a;
    (void)size;
    (void)align;
    return NULL; /* TODO */
}

void arena_reset(arena_t *a) { (void)a; /* TODO */ }

size_t arena_remaining(const arena_t *a) {
    (void)a;
    return 0; /* TODO */
}
