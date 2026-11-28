#ifndef BASEPRI_API_H
#define BASEPRI_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint8_t basepri;
    uint8_t primask;
} core_mask_t;
uint8_t prio_byte(uint32_t level, uint32_t bits);
bool irq_is_masked(const core_mask_t *c, uint8_t irq_prio_byte);
uint8_t basepri_raise(core_mask_t *c, uint8_t threshold);
void basepri_restore(core_mask_t *c, uint8_t old);
#endif
