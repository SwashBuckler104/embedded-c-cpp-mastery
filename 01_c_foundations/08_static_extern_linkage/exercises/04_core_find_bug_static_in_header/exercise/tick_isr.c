/* tick_isr.c - the SysTick interrupt handler: runs once per millisecond */
#include "api.h"
#include "tick.h"

void systick_handler(void) { g_ticks++; }
