#include "api.h"

#define HCLK_MAX_HZ 168000000u

int flash_wait_states(uint32_t hclk_hz, vdd_range_t range) {
    if (hclk_hz == 0u || hclk_hz > HCLK_MAX_HZ) {
        return -1;
    }
    const uint32_t step = (range == VDD_2V7_3V6) ? 30000000u : 24000000u;
    return (int)((hclk_hz - 1u) / step);
}

size_t clock_change_plan(uint32_t old_hz, uint32_t new_hz, vdd_range_t range, step_t out[3]) {
    const int ws_old = flash_wait_states(old_hz, range);
    const int ws_new = flash_wait_states(new_hz, range);
    if (ws_old < 0 || ws_new < 0) {
        return 0;
    }
    const step_t set = {STEP_SET_LATENCY, (uint32_t)ws_new};
    const step_t verify = {STEP_VERIFY_LATENCY, (uint32_t)ws_new};
    const step_t clock = {STEP_SWITCH_CLOCK, new_hz};
    if (ws_new == ws_old) {
        out[0] = clock;
        return 1;
    }
    if (ws_new > ws_old) { /* speeding up: flash must be ready first */
        out[0] = set;
        out[1] = verify;
        out[2] = clock;
    } else { /* slowing down: keep the extra wait states until the clock is slow */
        out[0] = clock;
        out[1] = set;
        out[2] = verify;
    }
    return 3;
}
