#include "api.h"
#include "tick.h"

uint32_t app_uptime_ms(void) { return g_ticks; }
