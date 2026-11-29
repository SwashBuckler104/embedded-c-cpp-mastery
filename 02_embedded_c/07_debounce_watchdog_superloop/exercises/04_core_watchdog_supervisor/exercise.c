#include "api.h"

void wdg_init(wdg_sup_t *s) {
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        s->task[i].used = false;
    }
    s->failed = false;
    s->culprit = -1;
}

int wdg_register(wdg_sup_t *s, uint32_t max_period_ms, uint32_t now_ms) {
    /* TODO */
    (void)s;
    (void)max_period_ms;
    (void)now_ms;
    return -1;
}

void wdg_checkin(wdg_sup_t *s, int id, uint32_t now_ms) {
    /* TODO */
    (void)s;
    (void)id;
    (void)now_ms;
}

bool wdg_service(wdg_sup_t *s, uint32_t now_ms) {
    /* TODO: kicks no matter what */
    (void)s;
    (void)now_ms;
    hw_watchdog_kick();
    return true;
}
