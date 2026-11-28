#ifndef TICK_API_H
#define TICK_API_H
#include <stdint.h>
void systick_handler(void);
uint32_t app_uptime_ms(void);
#endif
