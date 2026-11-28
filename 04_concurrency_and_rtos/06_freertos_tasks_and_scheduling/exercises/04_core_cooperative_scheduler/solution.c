#include "api.h"

void sched_init(scheduler_t *s, uint32_t start_tick) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        s->tasks[i].active = false;
    }
    s->now = start_tick;
}

bool sched_add(scheduler_t *s, task_fn fn, void *ctx, uint32_t period, uint32_t first_delay) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        sched_task_t *t = &s->tasks[i];
        if (!t->active) {
            t->fn = fn;
            t->ctx = ctx;
            t->period = period;
            t->next_run = s->now + first_delay;
            t->active = true;
            return true;
        }
    }
    return false; /* fixed table: no heap */
}

void sched_tick(scheduler_t *s) { s->now++; }

static bool due(uint32_t now, uint32_t next_run) {
    return (uint32_t)(now - next_run) < 0x80000000u; /* now - next_run >= 0, wrap-safe */
}

void sched_run_pending(scheduler_t *s) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        sched_task_t *t = &s->tasks[i];
        if (t->active && due(s->now, t->next_run)) {
            t->fn(t->ctx);
            if (t->period == 0u) {
                t->active = false;          /* one-shot */
            } else {
                t->next_run += t->period;   /* fixed rate: no drift */
            }
        }
    }
}
