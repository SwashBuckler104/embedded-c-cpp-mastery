#include "api.h"

int flash_wait_states(uint32_t hclk_hz, vdd_range_t range) {
    /* TODO */
    (void)range;
    return (int)(hclk_hz / 30000000u);
}

size_t clock_change_plan(uint32_t old_hz, uint32_t new_hz, vdd_range_t range, step_t out[3]) {
    /* TODO */
    (void)old_hz;
    (void)range;
    out[0] = (step_t){STEP_SWITCH_CLOCK, new_hz};
    return 1;
}
