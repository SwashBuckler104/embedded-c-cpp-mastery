/*
 * api.h - the two functions the rest of the firmware uses
 */
#ifndef TICK_API_H
#define TICK_API_H
#include <stdint.h>

void systick_handler(void);   /* called once per millisecond by the "hardware" */
uint32_t app_uptime_ms(void); /* milliseconds since boot */

#endif
