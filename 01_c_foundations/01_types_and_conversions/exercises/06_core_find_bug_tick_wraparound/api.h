#ifndef TICK_TIMEOUT_API_H
#define TICK_TIMEOUT_API_H
#include <stdbool.h>
#include <stdint.h>
bool timed_out(uint32_t now, uint32_t start, uint32_t timeout_ms);
#endif
