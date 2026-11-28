#include "api.h"

void startup_init(void) { /* TODO */ }

void subsystem_ready(EventBits_t bit) { (void)bit; /* TODO */ }

EventBits_t wait_for_subsystems(TickType_t timeout) {
    (void)timeout;
    return 0; /* TODO */
}
