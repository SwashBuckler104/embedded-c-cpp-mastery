#ifndef STACK_ALLOC_API_H
#define STACK_ALLOC_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint8_t *base;
    size_t cap;
    size_t top;
    size_t high_water;
} stack_alloc_t;
typedef size_t stack_marker_t;
void stack_init(stack_alloc_t *s, void *mem, size_t cap);
void *stack_push(stack_alloc_t *s, size_t size, size_t align);
stack_marker_t stack_mark(const stack_alloc_t *s);
void stack_release(stack_alloc_t *s, stack_marker_t m);
size_t stack_high_water(const stack_alloc_t *s);
#endif
