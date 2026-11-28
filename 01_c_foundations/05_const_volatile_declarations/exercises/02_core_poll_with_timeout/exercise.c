#include "api.h"

bool wait_bits_set(const volatile uint32_t *status, uint32_t mask, uint32_t max_polls,
                   void (*wait_tick)(void)) {
    /* TODO */
    (void)status;
    (void)mask;
    (void)max_polls;
    (void)wait_tick;
    return false;
}
