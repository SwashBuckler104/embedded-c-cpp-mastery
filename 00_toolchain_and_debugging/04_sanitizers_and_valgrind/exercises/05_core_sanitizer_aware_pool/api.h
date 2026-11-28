#ifndef SAN_POOL_API_H
#define SAN_POOL_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "emb/compiler.h"

#ifdef EMB_HAVE_ASAN
#include <sanitizer/asan_interface.h>
#define POOL_POISON(p, n) ASAN_POISON_MEMORY_REGION((p), (n))
#define POOL_UNPOISON(p, n) ASAN_UNPOISON_MEMORY_REGION((p), (n))
#else
#define POOL_POISON(p, n) ((void)(p), (void)(n))
#define POOL_UNPOISON(p, n) ((void)(p), (void)(n))
#endif

#define POOL_BLOCK_SIZE 24u
#define POOL_REDZONE 8u
#define POOL_STRIDE (POOL_BLOCK_SIZE + POOL_REDZONE)
#define POOL_BLOCKS 6u

typedef struct {
    _Alignas(8) uint8_t arena[POOL_BLOCKS * POOL_STRIDE];
    bool allocated[POOL_BLOCKS];
    uint32_t bad_frees;
} pool_t;

void pool_init(pool_t *p);
void *pool_alloc(pool_t *p);
bool pool_free(pool_t *p, void *blk);
size_t pool_available(const pool_t *p);
#endif
