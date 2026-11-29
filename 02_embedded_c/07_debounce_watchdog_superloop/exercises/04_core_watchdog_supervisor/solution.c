#include "api.h"

void wdg_init(wdg_sup_t *s) {
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        s->task[i].used = false;
    }
    s->failed = false;
    s->culprit = -1;
}

int wdg_register(wdg_sup_t *s, uint32_t max_period_ms, uint32_t now_ms) {
    if (max_period_ms == 0u) {
        return -1;
    }
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        if (!s->task[i].used) {
            s->task[i] = (wdg_task_t){max_period_ms, now_ms, true};
            return i;
        }
    }
    return -1;
}

void wdg_checkin(wdg_sup_t *s, int id, uint32_t now_ms) {
    if (id >= 0 && id < WDG_MAX_TASKS && s->task[id].used) {
        s->task[id].last_checkin = now_ms;
    }
}

bool wdg_service(wdg_sup_t *s, uint32_t now_ms) {
    if (s->failed) {
        return false; /* latched: let the hardware watchdog reset us */
    }
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        const wdg_task_t *t = &s->task[i];
        if (t->used && now_ms - t->last_checkin > t->max_period_ms) {
            s->failed = true;
            s->culprit = i;
            return false;
        }
    }
    hw_watchdog_kick();
    return true;
}
