#ifndef SPSC_BUG_API_H
#define SPSC_BUG_API_H
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#define Q_CAP 32u
typedef struct {
    uint64_t buf[Q_CAP];
    _Alignas(64) atomic_uint head;
    _Alignas(64) atomic_uint tail;
} queue_t;
void q_init(queue_t *q);
bool q_push(queue_t *q, uint64_t v);
bool q_pop(queue_t *q, uint64_t *out);
#endif
