#ifndef NESTED_CRIT_API_H
#define NESTED_CRIT_API_H
#include <stdint.h>
/* Simulated core, provided by the test (cpsid i / cpsie i / mrs / msr on target). */
void irq_disable(void);
void irq_enable(void);
uint32_t primask_get(void);
void primask_set(uint32_t primask);
/* Simulated flash controller step, provided by the test. */
void flash_hw_step(int step, uint32_t addr, uint32_t value);

void log_event(uint16_t code);
void flash_program_word(uint32_t addr, uint32_t value);
#endif
