#include <string.h>

#include "api.h"

static const size_t kClassSize[SLAB_CLASSES] = {16u, 32u, 64u, 128u};

static void init_class(slab_class_t *c, uint8_t *start, size_t bs, size_t count) {
    c->start = start;
    c->end = start + bs * count;
    c->block_size = bs;
    c->free_count = count;
    c->head = (count > 0u) ? start : NULL;
    for (size_t i = 0; i < count; i++) {
        void *next = (i + 1u < count) ? (void *)(start + (i + 1u) * bs) : NULL;
        memcpy(start + i * bs, &next, sizeof next);
    }
}

static void *class_alloc(slab_class_t *c) {
    void *blk = c->head;
    if (blk != NULL) {
        memcpy(&c->head, blk, sizeof c->head);
        c->free_count--;
    }
    return blk;
}

bool slab_init(slab_t *s, void *mem, size_t mem_size, const size_t counts[SLAB_CLASSES]) {
    if (mem == NULL || ((uintptr_t)mem & 15u) != 0u) {
        return false;
    }
    size_t need = 0;
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        if (counts[i] > (SIZE_MAX - need) / kClassSize[i]) {
            return false;
        }
        need += counts[i] * kClassSize[i];
    }
    if (need > mem_size) {
        return false;
    }
    uint8_t *cur = mem;
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        init_class(&s->cls[i], cur, kClassSize[i], counts[i]);
        cur += counts[i] * kClassSize[i];
    }
    return true;
}

void *slab_alloc(slab_t *s, size_t size) {
    if (size == 0u) {
        return NULL;
    }
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        if (size <= kClassSize[i]) {
            void *p = class_alloc(&s->cls[i]); /* smallest fitting class, then larger ones */
            if (p != NULL) {
                return p;
            }
        }
    }
    return NULL;
}

bool slab_free(slab_t *s, void *p) {
    const uintptr_t a = (uintptr_t)p;
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        slab_class_t *c = &s->cls[i];
        if (a >= (uintptr_t)c->start && a < (uintptr_t)c->end) {
            if ((a - (uintptr_t)c->start) % c->block_size != 0u) {
                return false;
            }
            memcpy(p, &c->head, sizeof c->head);
            c->head = p;
            c->free_count++;
            return true;
        }
    }
    return false;
}

size_t slab_free_count(const slab_t *s, unsigned cls) {
    return (cls < SLAB_CLASSES) ? s->cls[cls].free_count : 0u;
}
