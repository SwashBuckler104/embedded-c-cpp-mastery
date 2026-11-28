#include "api.h"

void stack_init(stack_alloc_t *s, void *mem, size_t cap) {
    s->base = mem;
    s->cap = cap;
    s->top = 0;
    s->high_water = 0;
}

void *stack_push(stack_alloc_t *s, size_t size, size_t align) {
    (void)s;
    (void)size;
    (void)align;
    return NULL; /* TODO */
}

stack_marker_t stack_mark(const stack_alloc_t *s) {
    (void)s;
    return 0; /* TODO */
}

void stack_release(stack_alloc_t *s, stack_marker_t m) {
    (void)s;
    (void)m; /* TODO */
}

size_t stack_high_water(const stack_alloc_t *s) {
    (void)s;
    return 0; /* TODO */
}
