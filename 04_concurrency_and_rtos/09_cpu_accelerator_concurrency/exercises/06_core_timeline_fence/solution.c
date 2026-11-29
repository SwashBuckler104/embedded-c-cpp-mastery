#include <sched.h>

#include "api.h"

void tl_init(timeline_t *t, uint32_t start) {
    t->submitted = start;
    atomic_init(&t->completed, start);
}

uint32_t tl_next(timeline_t *t) {
    t->submitted++; /* unsigned: wraps from 0xFFFFFFFF to 0, well-defined */
    return t->submitted;
}

void tl_signal(timeline_t *t, uint32_t fence) {
    /* Release: the job's outputs, written before this, are visible to whoever acquires it. */
    atomic_store_explicit(&t->completed, fence, memory_order_release);
}

bool tl_signaled(timeline_t *t, uint32_t fence) {
    const uint32_t done = atomic_load_explicit(&t->completed, memory_order_acquire);
    /* "done >= fence" breaks at the wrap (0 >= 0xFFFFFFFF is false). The distance done - fence,
     * taken modulo 2^32 and read as signed, is >= 0 when done is at or after fence, as long as
     * the two are less than 2^31 apart. The conversion to int32_t is implementation-defined for
     * values above INT32_MAX in C17 (two's complement wrap on every mainstream compiler); test
     * the top bit instead to stay fully portable. */
    return ((done - fence) & 0x80000000u) == 0u;
}

uint32_t tl_pending(timeline_t *t) {
    return t->submitted - atomic_load_explicit(&t->completed, memory_order_acquire);
}

bool tl_wait(timeline_t *t, uint32_t fence, uint32_t max_yields) {
    for (uint32_t i = 0; i <= max_yields; i++) {
        if (tl_signaled(t, fence)) {
            return true;
        }
        sched_yield(); /* on target: WFE, or block on the completion interrupt */
    }
    return false;
}
