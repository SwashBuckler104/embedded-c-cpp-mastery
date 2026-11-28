#ifndef FIXED_POOL_API_H
#define FIXED_POOL_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    void *free_head;
    size_t block_size;
    size_t count;
    size_t free_count;
    uint8_t *start;
    uint8_t *end;
} pool_t;
bool pool_init(pool_t *p, void *mem, size_t mem_size, size_t block_size);
void *pool_alloc(pool_t *p);
void pool_free(pool_t *p, void *blk);
size_t pool_free_count(const pool_t *p);
#endif
