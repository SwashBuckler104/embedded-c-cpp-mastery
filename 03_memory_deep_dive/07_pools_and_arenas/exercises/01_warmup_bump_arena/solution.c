#include "api.h"

void arena_init(arena_t *a, void *mem, size_t cap) {
    a->base = mem;
    a->cap = cap;
    a->used = 0;
}

void *arena_alloc(arena_t *a, size_t size, size_t align) {
    const uintptr_t next = (uintptr_t)(a->base + a->used);
    const size_t pad = (size_t)((0u - next) & (align - 1u));
    const size_t left = a->cap - a->used;
    if (pad > left || size > left - pad) {
        return NULL;
    }
    void *p = a->base + a->used + pad;
    a->used += pad + size;
    return p;
}

void arena_reset(arena_t *a) { a->used = 0; }

size_t arena_remaining(const arena_t *a) { return a->cap - a->used; }
