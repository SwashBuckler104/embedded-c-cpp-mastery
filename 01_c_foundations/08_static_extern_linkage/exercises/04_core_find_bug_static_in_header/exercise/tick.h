/* tick.h - shared by tick_isr.c and app.c */
#ifndef TICK_H
#define TICK_H
#include <stdint.h>

/* Millisecond counter, incremented by the SysTick interrupt. */
static volatile uint32_t g_ticks;

#endif
