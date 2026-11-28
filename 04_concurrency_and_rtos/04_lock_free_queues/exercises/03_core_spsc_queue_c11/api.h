#ifndef SPSC_C11_API_H
#define SPSC_C11_API_H
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#define SPSC_CAP 64u
typedef struct {
    uint32_t buf[SPSC_CAP];
    _Alignas(64) atomic_uint head;
    _Alignas(64) atomic_uint tail;
} spsc_t;
void spsc_init(spsc_t *q);
bool spsc_push(spsc_t *q, uint32_t v);
bool spsc_pop(spsc_t *q, uint32_t *out);
#endif
