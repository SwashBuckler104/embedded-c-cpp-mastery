#include "api.h"

#define FLAG(n) (UINT32_C(1) << (n)) /* unsigned: bit 31 is just a bit */

uint32_t fault_raise(uint32_t status, unsigned fault) { return status | FLAG(fault); }

uint32_t fault_clear(uint32_t status, unsigned fault) { return status & ~FLAG(fault); }

bool fault_active(uint32_t status, unsigned fault) { return (status & FLAG(fault)) != 0u; }

uint8_t fault_summary(uint32_t status, uint8_t ignore_mask) {
    /* Work in uint32_t, then keep exactly the low 8 bits. */
    return (uint8_t)(status & ~(uint32_t)ignore_mask & 0xFFu);
}
