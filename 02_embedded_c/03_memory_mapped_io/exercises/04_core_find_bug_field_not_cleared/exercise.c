#include "api.h"

void drv_set_mode(drv_regs_t *d, uint32_t mode) { d->CR |= mode << DRV_CR_MODE_Pos; }

void drv_set_current(drv_regs_t *d, uint32_t steps) { d->CR |= steps << DRV_CR_CURRENT_Pos; }
