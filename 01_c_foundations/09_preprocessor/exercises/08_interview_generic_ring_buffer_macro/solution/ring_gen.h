#ifndef RING_GEN_H
#define RING_GEN_H
#include <stdbool.h>
#include <stdint.h>

/* Generates a typed, fixed-capacity ring buffer called name##_t with
 * name##_init/push/pop/count. capacity must be a power of two (checked at
 * compile time). Not thread- or ISR-safe as written. */
#define DEFINE_RING(name, type, capacity)                                         \
    _Static_assert((capacity) > 0 && ((capacity) & ((capacity) - 1)) == 0,        \
                   #name ": capacity must be a power of two");                    \
    typedef struct {                                                              \
        type buf[capacity];                                                       \
        uint32_t head, tail; /* free-running; index = value & (capacity - 1) */   \
    } name##_t;                                                                   \
    static inline void name##_init(name##_t *r) { r->head = r->tail = 0; }        \
    static inline uint32_t name##_count(const name##_t *r) {                      \
        return r->head - r->tail; /* correct across the 2^32 wrap */              \
    }                                                                             \
    static inline bool name##_push(name##_t *r, type v) {                         \
        if (name##_count(r) == (uint32_t)(capacity)) {                            \
            return false;                                                         \
        }                                                                         \
        r->buf[r->head & ((uint32_t)(capacity) - 1u)] = v;                        \
        r->head++;                                                                \
        return true;                                                              \
    }                                                                             \
    static inline bool name##_pop(name##_t *r, type *out) {                       \
        if (r->head == r->tail) {                                                 \
            return false;                                                         \
        }                                                                         \
        *out = r->buf[r->tail & ((uint32_t)(capacity) - 1u)];                     \
        r->tail++;                                                                \
        return true;                                                              \
    }

#endif
