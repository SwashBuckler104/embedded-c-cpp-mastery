#ifndef RINGBUF_API_H
#define RINGBUF_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define RB_CAP 16u
typedef struct {
    uint8_t buf[RB_CAP];
    uint32_t head, tail;
} ringbuf_t;
void rb_init(ringbuf_t *r);
bool rb_push(ringbuf_t *r, uint8_t v);
bool rb_pop(ringbuf_t *r, uint8_t *out);
bool rb_peek(const ringbuf_t *r, uint8_t *out);
size_t rb_count(const ringbuf_t *r);
#endif
