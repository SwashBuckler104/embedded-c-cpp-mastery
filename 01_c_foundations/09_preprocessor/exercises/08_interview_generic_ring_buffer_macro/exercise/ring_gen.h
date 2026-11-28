#ifndef RING_GEN_H
#define RING_GEN_H
#include <stdbool.h>
#include <stdint.h>

/* TODO: a real implementation. This stub generates the right names and
 * types so the tests compile, but nothing works and capacity isn't checked. */
#define DEFINE_RING(name, type, capacity)                                         \
    typedef struct {                                                              \
        type buf[capacity];                                                       \
        uint32_t head, tail;                                                      \
    } name##_t;                                                                   \
    static inline void name##_init(name##_t *r) { r->head = r->tail = 0; }        \
    static inline bool name##_push(name##_t *r, type v) {                         \
        (void)r;                                                                  \
        (void)v;                                                                  \
        return false;                                                             \
    }                                                                             \
    static inline bool name##_pop(name##_t *r, type *out) {                       \
        (void)r;                                                                  \
        (void)out;                                                                \
        return false;                                                             \
    }                                                                             \
    static inline uint32_t name##_count(const name##_t *r) {                      \
        (void)r;                                                                  \
        return 0;                                                                 \
    }

#endif
