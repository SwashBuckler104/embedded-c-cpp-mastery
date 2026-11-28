#include "api.h"

/* Bug was: OR can only set bits, so a field could never be lowered. Clear
 * the field, then insert the (masked) new value. */

void drv_set_mode(drv_regs_t *d, uint32_t mode) {
    d->CR = (d->CR & ~DRV_CR_MODE_Msk) | ((mode << DRV_CR_MODE_Pos) & DRV_CR_MODE_Msk);
}

void drv_set_current(drv_regs_t *d, uint32_t steps) {
    d->CR = (d->CR & ~DRV_CR_CURRENT_Msk) | ((steps << DRV_CR_CURRENT_Pos) & DRV_CR_CURRENT_Msk);
}
