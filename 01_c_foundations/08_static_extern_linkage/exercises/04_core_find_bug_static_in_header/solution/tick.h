/* tick.h - shared by tick_isr.c and app.c */
#ifndef TICK_H
#define TICK_H
#include <stdint.h>

/* Read the millisecond counter. The counter itself is private to tick_isr.c. */
uint32_t tick_now(void);

#endif
