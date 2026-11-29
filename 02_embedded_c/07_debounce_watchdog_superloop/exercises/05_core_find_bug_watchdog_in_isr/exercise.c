#include <stdint.h>

#include "api.h"

static volatile uint32_t s_ticks;

void tick_isr(void) {
    s_ticks++;
    if (s_ticks % 100u == 0u) {
        hw_watchdog_kick(); /* "kick it from somewhere reliable" */
    }
}

void main_loop_iteration(void) {
    /* read sensors, run control, talk to the ground station ... */
}
