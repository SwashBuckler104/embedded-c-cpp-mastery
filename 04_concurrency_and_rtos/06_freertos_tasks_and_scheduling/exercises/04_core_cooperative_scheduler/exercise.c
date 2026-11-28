#include "api.h"

void sched_init(scheduler_t *s, uint32_t start_tick) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        s->tasks[i].active = false;
    }
    s->now = start_tick;
}

bool sched_add(scheduler_t *s, task_fn fn, void *ctx, uint32_t period, uint32_t first_delay) {
    (void)s;
    (void)fn;
    (void)ctx;
    (void)period;
    (void)first_delay;
    return false; /* TODO */
}

void sched_tick(scheduler_t *s) { s->now++; }

void sched_run_pending(scheduler_t *s) { (void)s; /* TODO */ }
