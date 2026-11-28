#ifndef ISR_POOL_API_H
#define ISR_POOL_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t (*enter)(void);
    void (*exit)(uint32_t previous);
} crit_ops_t;
typedef struct {
    void *head;
    size_t block_size;
    size_t free_count;
    const crit_ops_t *ops;
} ipool_t;
bool ipool_init(ipool_t *p, void *mem, size_t mem_size, size_t block_size, const crit_ops_t *ops);
void *ipool_alloc(ipool_t *p);
void ipool_free(ipool_t *p, void *blk);
size_t ipool_free_count(const ipool_t *p);
#endif
