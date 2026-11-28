#ifndef SLAB_API_H
#define SLAB_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define SLAB_CLASSES 4
typedef struct {
    void *head;
    uint8_t *start;
    uint8_t *end;
    size_t block_size;
    size_t free_count;
} slab_class_t;
typedef struct {
    slab_class_t cls[SLAB_CLASSES];
} slab_t;
bool slab_init(slab_t *s, void *mem, size_t mem_size, const size_t counts[SLAB_CLASSES]);
void *slab_alloc(slab_t *s, size_t size);
bool slab_free(slab_t *s, void *p);
size_t slab_free_count(const slab_t *s, unsigned cls);
#endif
