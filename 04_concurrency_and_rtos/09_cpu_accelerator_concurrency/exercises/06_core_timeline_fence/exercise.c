#include <sched.h>

#include "api.h"

void tl_init(timeline_t *t, uint32_t start) {
    t->submitted = start;
    atomic_init(&t->completed, start);
}

uint32_t tl_next(timeline_t *t) {
    /* TODO */
    (void)t;
    return 0;
}

void tl_signal(timeline_t *t, uint32_t fence) {
    /* TODO */
    (void)t;
    (void)fence;
}

bool tl_signaled(timeline_t *t, uint32_t fence) {
    /* TODO */
    (void)t;
    (void)fence;
    return false;
}

uint32_t tl_pending(timeline_t *t) {
    /* TODO */
    (void)t;
    return 0;
}

bool tl_wait(timeline_t *t, uint32_t fence, uint32_t max_yields) {
    /* TODO */
    (void)t;
    (void)fence;
    (void)max_yields;
    return false;
}
