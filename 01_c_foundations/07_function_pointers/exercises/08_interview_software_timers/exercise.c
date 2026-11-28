#include <string.h>

#include "api.h"

void timers_init(timer_service_t *s) { memset(s, 0, sizeof *s); }

int timer_start(timer_service_t *s, uint32_t now_ms, uint32_t period_ms, bool periodic,
                timer_cb_t cb, void *ctx) {
    /* TODO */
    (void)s;
    (void)now_ms;
    (void)period_ms;
    (void)periodic;
    (void)cb;
    (void)ctx;
    return -1;
}

bool timer_stop(timer_service_t *s, int id) {
    /* TODO */
    (void)s;
    (void)id;
    return false;
}

size_t timers_process(timer_service_t *s, uint32_t now_ms) {
    /* TODO */
    (void)s;
    (void)now_ms;
    return 0;
}
