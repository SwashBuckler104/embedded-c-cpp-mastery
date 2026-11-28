#include "api.h"

uint8_t prio_byte(uint32_t level, uint32_t bits) {
    /* TODO */
    (void)bits;
    return (uint8_t)level;
}

bool irq_is_masked(const core_mask_t *c, uint8_t irq_prio_byte) {
    /* TODO: this treats BASEPRI like a plain "mask below" with no special 0 */
    return c->primask || irq_prio_byte <= c->basepri;
}

uint8_t basepri_raise(core_mask_t *c, uint8_t threshold) {
    /* TODO: BASEPRI_MAX semantics */
    uint8_t old = c->basepri;
    c->basepri = threshold;
    return old;
}

void basepri_restore(core_mask_t *c, uint8_t old) { c->basepri = old; }
