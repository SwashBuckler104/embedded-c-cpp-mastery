#include "api.h"
#include "tick.h"

void systick_handler(void) { g_ticks++; }
