#include "api.h"

void stack_init(stack_alloc_t *s, void *mem, size_t cap) {
    s->base = mem;
    s->cap = cap;
    s->top = 0;
    s->high_water = 0;
}

void *stack_push(stack_alloc_t *s, size_t size, size_t align) {
    const uintptr_t next = (uintptr_t)(s->base + s->top);
    const size_t pad = (size_t)((0u - next) & (align - 1u));
    const size_t left = s->cap - s->top;
    if (pad > left || size > left - pad) {
        return NULL;
    }
    void *p = s->base + s->top + pad;
    s->top += pad + size;
    if (s->top > s->high_water) {
        s->high_water = s->top;
    }
    return p;
}

stack_marker_t stack_mark(const stack_alloc_t *s) { return s->top; }

void stack_release(stack_alloc_t *s, stack_marker_t m) {
    if (m <= s->top) {
        s->top = m;
    }
}

size_t stack_high_water(const stack_alloc_t *s) { return s->high_water; }
