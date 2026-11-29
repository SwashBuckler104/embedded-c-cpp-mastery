#ifndef FLASH_WAIT_STATES_API_H
#define FLASH_WAIT_STATES_API_H
#include <stddef.h>
#include <stdint.h>

typedef enum { VDD_2V7_3V6, VDD_2V4_2V7 } vdd_range_t;
typedef enum { STEP_SET_LATENCY, STEP_VERIFY_LATENCY, STEP_SWITCH_CLOCK } step_kind_t;
typedef struct {
    step_kind_t kind;
    uint32_t value;
} step_t;

int flash_wait_states(uint32_t hclk_hz, vdd_range_t range);
size_t clock_change_plan(uint32_t old_hz, uint32_t new_hz, vdd_range_t range, step_t out[3]);
#endif
