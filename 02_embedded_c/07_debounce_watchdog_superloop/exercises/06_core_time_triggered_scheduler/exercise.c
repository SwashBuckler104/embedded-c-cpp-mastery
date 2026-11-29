#include "api.h"

void sched_init(sched_t *s, uint32_t (*now_ms)(void)) {
    s->count = 0;
    s->now_ms = now_ms;
}

bool sched_add(sched_t *s, task_fn fn, void *ctx, uint32_t period_ms, uint32_t offset_ms) {
    /* TODO */
    (void)s;
    (void)fn;
    (void)ctx;
    (void)period_ms;
    (void)offset_ms;
    return false;
}

size_t sched_run_once(sched_t *s) {
    /* TODO */
    (void)s;
    return 0;
}
