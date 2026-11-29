#include "api.h"

static volatile uint32_t s_ticks;

void TIM2_IRQHandler(void) {
    s_ticks++;
    reg_write(TIM2_SR, ~TIM_SR_UIF); /* UIF is cleared by writing 0 to it */
}

uint32_t ticks(void) { return s_ticks; }
