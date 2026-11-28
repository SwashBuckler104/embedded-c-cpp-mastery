#ifndef BUMP_ARENA_API_H
#define BUMP_ARENA_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint8_t *base;
    size_t cap;
    size_t used;
} arena_t;
void arena_init(arena_t *a, void *mem, size_t cap);
void *arena_alloc(arena_t *a, size_t size, size_t align);
void arena_reset(arena_t *a);
size_t arena_remaining(const arena_t *a);
#endif
