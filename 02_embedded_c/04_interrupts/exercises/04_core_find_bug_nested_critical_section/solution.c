#include "api.h"

#define LOG_SIZE 16u
static uint16_t s_log[LOG_SIZE];
static uint32_t s_log_head;

/* Bug was: each critical section ended with an unconditional irq_enable(),
 * so log_event() unmasked interrupts in the middle of flash_program_word's
 * critical section. Save PRIMASK on entry and restore it on exit, so
 * sections nest. */

void log_event(uint16_t code) {
    uint32_t saved = primask_get();
    irq_disable();
    s_log[s_log_head % LOG_SIZE] = code;
    s_log_head++;
    primask_set(saved);
}

void flash_program_word(uint32_t addr, uint32_t value) {
    uint32_t saved = primask_get();
    irq_disable();
    flash_hw_step(1, addr, value); /* unlock */
    log_event(0x0F01);
    flash_hw_step(2, addr, value); /* program */
    flash_hw_step(3, addr, value); /* lock */
    primask_set(saved);
}
