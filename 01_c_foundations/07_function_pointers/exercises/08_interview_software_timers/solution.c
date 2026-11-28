#include <string.h>

#include "api.h"

void timers_init(timer_service_t *s) { memset(s, 0, sizeof *s); }

int timer_start(timer_service_t *s, uint32_t now_ms, uint32_t period_ms, bool periodic,
                timer_cb_t cb, void *ctx) {
    if (cb == NULL || period_ms == 0u || period_ms >= 0x80000000u) {
        return -1;
    }
    for (int id = 0; id < TIMER_MAX; id++) {
        if (!s->t[id].active) {
            s->t[id] = (sw_timer_t){.active = true, .periodic = periodic, .period_ms = period_ms,
                                    .start_ms = now_ms, .cb = cb, .ctx = ctx};
            return id;
        }
    }
    return -1;
}

bool timer_stop(timer_service_t *s, int id) {
    if (id < 0 || id >= TIMER_MAX || !s->t[id].active) {
        return false;
    }
    s->t[id].active = false;
    return true;
}

size_t timers_process(timer_service_t *s, uint32_t now_ms) {
    /* Pass 1: snapshot which timers are due right now. Timers started by
     * callbacks during pass 2 are not in the snapshot, so they can't fire. */
    bool due[TIMER_MAX];
    uint32_t seen_start[TIMER_MAX];
    timer_cb_t seen_cb[TIMER_MAX];
    for (int id = 0; id < TIMER_MAX; id++) {
        const sw_timer_t *t = &s->t[id];
        due[id] = t->active && (uint32_t)(now_ms - t->start_ms) >= t->period_ms;
        seen_start[id] = t->start_ms;
        seen_cb[id] = t->cb;
    }
    /* Pass 2: fire. Re-check each one: an earlier callback may have stopped it,
     * or stopped it and reused the slot for a new timer. */
    size_t fired = 0;
    for (int id = 0; id < TIMER_MAX; id++) {
        sw_timer_t *t = &s->t[id];
        if (!due[id] || !t->active || t->start_ms != seen_start[id] || t->cb != seen_cb[id]) {
            continue;
        }
        if (t->periodic) {
            uint32_t missed = (uint32_t)(now_ms - t->start_ms) / t->period_ms; /* >= 1 */
            t->start_ms += missed * t->period_ms; /* keep the phase, skip missed periods */
        } else {
            t->active = false; /* before the callback, so it may restart itself */
        }
        t->cb(t->ctx);
        fired++;
    }
    return fired;
}
