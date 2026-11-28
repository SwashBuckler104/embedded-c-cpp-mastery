#ifndef POLL_TIMEOUT_API_H
#define POLL_TIMEOUT_API_H
#include <stdbool.h>
#include <stdint.h>
bool wait_bits_set(const volatile uint32_t *status, uint32_t mask, uint32_t max_polls,
                   void (*wait_tick)(void));
#endif
