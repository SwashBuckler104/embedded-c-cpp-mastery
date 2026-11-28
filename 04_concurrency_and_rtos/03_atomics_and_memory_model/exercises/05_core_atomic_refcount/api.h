#ifndef REFCOUNT_API_H
#define REFCOUNT_API_H
#include <stdatomic.h>
#include <stdint.h>
typedef struct shared_buf {
    atomic_uint refs;
    void (*destroy)(struct shared_buf *self);
    uint8_t data[64];
} shared_buf_t;
void sb_init(shared_buf_t *b, void (*destroy)(shared_buf_t *));
void sb_retain(shared_buf_t *b);
void sb_release(shared_buf_t *b);
#endif
