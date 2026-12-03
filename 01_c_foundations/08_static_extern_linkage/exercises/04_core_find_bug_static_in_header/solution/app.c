/* app.c - the application side: reads the uptime */
#include "api.h"
#include "tick.h"

uint32_t app_uptime_ms(void) { return tick_now(); }
