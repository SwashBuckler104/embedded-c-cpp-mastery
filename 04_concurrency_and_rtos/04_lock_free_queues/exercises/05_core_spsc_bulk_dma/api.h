#ifndef BYTERING_API_H
#define BYTERING_API_H
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#define BYTERING_CAP 256u
typedef struct {
    uint8_t buf[BYTERING_CAP];
    _Alignas(64) atomic_uint head;
    _Alignas(64) atomic_uint tail;
} bytering_t;
void br_init(bytering_t *r);
size_t br_write_region(bytering_t *r, uint8_t **p);
void br_write_commit(bytering_t *r, size_t n);
size_t br_read_region(bytering_t *r, const uint8_t **p);
void br_read_commit(bytering_t *r, size_t n);
#endif
