#include <stdbool.h>
#include <stdint.h>

#include "api.h"

static volatile uint32_t s_ticks;
static volatile bool s_alive; /* set by the main loop, consumed by the ISR */

/* Bug was: the tick ISR kicked unconditionally, and interrupts keep running
 * when the main loop hangs, so the watchdog could never fire. Now the ISR
 * kicks only if the main loop proved it ran since the last kick. */
void tick_isr(void) {
    s_ticks++;
    if (s_ticks % 100u == 0u && s_alive) {
        s_alive = false;
        hw_watchdog_kick();
    }
}

void main_loop_iteration(void) {
    /* read sensors, run control, talk to the ground station ... */
    s_alive = true;
}
