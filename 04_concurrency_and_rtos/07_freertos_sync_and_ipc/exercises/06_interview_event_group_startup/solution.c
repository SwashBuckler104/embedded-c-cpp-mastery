#include "api.h"

static StaticEventGroup_t s_eg_buf;
static EventGroupHandle_t s_eg;

void startup_init(void) { s_eg = xEventGroupCreateStatic(&s_eg_buf); }

void subsystem_ready(EventBits_t bit) { (void)xEventGroupSetBits(s_eg, bit); }

EventBits_t wait_for_subsystems(TickType_t timeout) {
    /* pdFALSE: leave the bits set for other waiters; pdTRUE: wait for ALL of them */
    return xEventGroupWaitBits(s_eg, READY_ALL, pdFALSE, pdTRUE, timeout) & READY_ALL;
}
