#ifndef DRV_FIELD_API_H
#define DRV_FIELD_API_H
#include <stdint.h>
typedef struct {
    volatile uint32_t CR;
} drv_regs_t;
#define DRV_CR_MODE_Pos 0u
#define DRV_CR_MODE_Msk (3u << DRV_CR_MODE_Pos)
#define DRV_CR_CURRENT_Pos 4u
#define DRV_CR_CURRENT_Msk (15u << DRV_CR_CURRENT_Pos)
#define DRV_CR_ENABLE_Msk (1u << 8)
void drv_set_mode(drv_regs_t *d, uint32_t mode);
void drv_set_current(drv_regs_t *d, uint32_t steps);
#endif
