#include "api.h"

bool wait_bits_set(const volatile uint32_t *status, uint32_t mask, uint32_t max_polls,
                   void (*wait_tick)(void)) {
    for (uint32_t i = 0; i < max_polls; i++) {
        const uint32_t value = *status; /* exactly one volatile read per poll */
        if ((value & mask) == mask) {
            return true;
        }
        if (i + 1u < max_polls) {
            wait_tick();
        }
    }
    return false;
}
