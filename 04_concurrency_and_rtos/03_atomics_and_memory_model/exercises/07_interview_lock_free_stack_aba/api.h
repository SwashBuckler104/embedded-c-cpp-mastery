#ifndef LFSTACK_API_H
#define LFSTACK_API_H
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#define LFS_CAP 256u
#define LFS_NIL 0xFFFFFFFFu
typedef struct {
    _Atomic uint64_t head;
    _Atomic uint32_t next[LFS_CAP];
} lfstack_t;
void lfs_init(lfstack_t *s);
void lfs_push(lfstack_t *s, uint32_t idx);
bool lfs_pop(lfstack_t *s, uint32_t *idx);
uint32_t lfs_tag(const lfstack_t *s);
#endif
