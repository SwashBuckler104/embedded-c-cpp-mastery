/* tick_isr.c - the SysTick interrupt handler: runs once per millisecond */
#include "api.h"
#include "tick.h"

/* The ONE definition, with internal linkage: only this file can modify it. */
static volatile uint32_t s_ticks;

void systick_handler(void) { s_ticks++; }

/* A single aligned 32-bit load is atomic on 32-bit MCUs, so readers need no
 * critical section. A 64-bit counter would (see module 04). */
uint32_t tick_now(void) { return s_ticks; }
