#include "api.h"

uint8_t prio_byte(uint32_t level, uint32_t bits) { return (uint8_t)((level << (8u - bits)) & 0xFFu); }

bool irq_is_masked(const core_mask_t *c, uint8_t irq_prio_byte) {
    return c->primask != 0u || (c->basepri != 0u && irq_prio_byte >= c->basepri);
}

uint8_t basepri_raise(core_mask_t *c, uint8_t threshold) {
    uint8_t old = c->basepri;
    /* BASEPRI_MAX: only ever increases the masking (lower non-zero value). */
    if (threshold != 0u && (c->basepri == 0u || threshold < c->basepri)) {
        c->basepri = threshold;
    }
    return old;
}

void basepri_restore(core_mask_t *c, uint8_t old) { c->basepri = old; }
