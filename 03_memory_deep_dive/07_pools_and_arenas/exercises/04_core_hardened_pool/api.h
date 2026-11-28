#ifndef HARDENED_POOL_API_H
#define HARDENED_POOL_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef enum {
    POOL_OK,
    POOL_ERR_NULL,
    POOL_ERR_FOREIGN,
    POOL_ERR_MISALIGNED,
    POOL_ERR_DOUBLE_FREE
} pool_status_t;
#define HPOOL_MAX_BLOCKS 64u
#define HPOOL_POISON 0xDDu
typedef struct {
    uint8_t *start;
    size_t block_size;
    size_t count;
    uint64_t used;
} hpool_t;
bool hpool_init(hpool_t *p, void *mem, size_t mem_size, size_t block_size);
void *hpool_alloc(hpool_t *p);
pool_status_t hpool_free(hpool_t *p, void *blk);
size_t hpool_in_use(const hpool_t *p);
#endif
