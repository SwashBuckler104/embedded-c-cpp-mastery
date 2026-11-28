#include "api.h"

#define LOG_SIZE 16u
static uint16_t s_log[LOG_SIZE];
static uint32_t s_log_head;

void log_event(uint16_t code) {
    irq_disable();
    s_log[s_log_head % LOG_SIZE] = code;
    s_log_head++;
    irq_enable();
}

void flash_program_word(uint32_t addr, uint32_t value) {
    irq_disable();
    flash_hw_step(1, addr, value); /* unlock */
    log_event(0x0F01);
    flash_hw_step(2, addr, value); /* program */
    flash_hw_step(3, addr, value); /* lock */
    irq_enable();
}
