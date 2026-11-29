#ifndef ISR_REENTRY_API_H
#define ISR_REENTRY_API_H
#include <stdint.h>

#define TIM2_SR 0x40000010u
#define TIM_SR_UIF 0x1u

void TIM2_IRQHandler(void);
uint32_t ticks(void);

/* Provided by the platform (modelled by the test). */
uint32_t reg_read(uint32_t addr);
void reg_write(uint32_t addr, uint32_t value);
void cpu_dsb(void);
#endif
