#include "api.h"

#define FLAG(n) (1 << (n))

uint32_t fault_raise(uint32_t status, unsigned fault) { return status | (uint32_t)FLAG(fault); }

uint32_t fault_clear(uint32_t status, unsigned fault) { return status & (uint32_t)~FLAG(fault); }

bool fault_active(uint32_t status, unsigned fault) {
    return (status & (uint32_t)FLAG(fault)) != 0u;
}

uint8_t fault_summary(uint32_t status, uint8_t ignore_mask) {
    /* keep the low byte, drop the ignored bits */
    const uint32_t low = status & (uint32_t)~ignore_mask;
    return (uint8_t)(low > 0xFFu ? 0xFFu : low);
}
