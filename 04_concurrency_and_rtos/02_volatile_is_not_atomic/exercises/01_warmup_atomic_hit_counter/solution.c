#include <stdatomic.h>

#include "api.h"

static atomic_uint_least32_t s_hits;

void hits_record(void) { atomic_fetch_add_explicit(&s_hits, 1u, memory_order_relaxed); }

uint32_t hits_take(void) {
    return (uint32_t)atomic_exchange_explicit(&s_hits, 0u, memory_order_relaxed);
}
