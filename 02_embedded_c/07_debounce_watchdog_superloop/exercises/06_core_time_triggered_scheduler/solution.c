#include "api.h"

void sched_init(sched_t *s, uint32_t (*now_ms)(void)) {
    s->count = 0;
    s->now_ms = now_ms;
}

bool sched_add(sched_t *s, task_fn fn, void *ctx, uint32_t period_ms, uint32_t offset_ms) {
    if (fn == NULL || period_ms == 0u || s->count >= SCHED_MAX) {
        return false;
    }
    s->task[s->count++] = (sched_task_t){fn, ctx, period_ms, s->now_ms() + offset_ms, 0u, 0u};
    return true;
}

static bool reached(uint32_t now, uint32_t t) { return (int32_t)(now - t) >= 0; }

size_t sched_run_once(sched_t *s) {
    size_t ran = 0;
    for (size_t i = 0; i < s->count; i++) {
        sched_task_t *t = &s->task[i];
        if (!reached(s->now_ms(), t->next_due)) { /* re-read: earlier tasks took time */
            continue;
        }
        t->fn(t->ctx);
        t->runs++;
        ran++;
        t->next_due += t->period;
        uint32_t after = s->now_ms();
        if (reached(after, t->next_due)) {
            /* Late by a period or more: count it, skip the missed slots, keep the phase. */
            t->overruns++;
            uint32_t behind = after - t->next_due;
            t->next_due += (behind / t->period + 1u) * t->period;
        }
    }
    return ran;
}
