#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(wait_states_at_3v3) {
    CHECK_EQ(flash_wait_states(16000000u, VDD_2V7_3V6), 0);  /* HSI after reset */
    CHECK_EQ(flash_wait_states(30000000u, VDD_2V7_3V6), 0);
    CHECK_EQ(flash_wait_states(30000001u, VDD_2V7_3V6), 1);
    CHECK_EQ(flash_wait_states(84000000u, VDD_2V7_3V6), 2);
    CHECK_EQ(flash_wait_states(120000000u, VDD_2V7_3V6), 3);
    CHECK_EQ(flash_wait_states(168000000u, VDD_2V7_3V6), 5);
}

TEST(wait_states_at_low_voltage) {
    CHECK_EQ(flash_wait_states(24000000u, VDD_2V4_2V7), 0);
    CHECK_EQ(flash_wait_states(25000000u, VDD_2V4_2V7), 1);
    CHECK_EQ(flash_wait_states(168000000u, VDD_2V4_2V7), 6);
}

TEST(out_of_range) {
    CHECK_EQ(flash_wait_states(0u, VDD_2V7_3V6), -1);
    CHECK_EQ(flash_wait_states(168000001u, VDD_2V7_3V6), -1);
    CHECK_EQ(flash_wait_states(180000000u, VDD_2V4_2V7), -1);
}

TEST(speeding_up_sets_latency_first) {
    step_t s[3] = {{0, 0}, {0, 0}, {0, 0}};
    REQUIRE_EQ(clock_change_plan(16000000u, 168000000u, VDD_2V7_3V6, s), 3);
    CHECK_EQ(s[0].kind, STEP_SET_LATENCY);
    CHECK_EQ(s[0].value, 5);
    CHECK_EQ(s[1].kind, STEP_VERIFY_LATENCY);
    CHECK_EQ(s[1].value, 5);
    CHECK_EQ(s[2].kind, STEP_SWITCH_CLOCK);
    CHECK_EQ(s[2].value, 168000000u);
}

TEST(slowing_down_switches_clock_first) {
    step_t s[3] = {{0, 0}, {0, 0}, {0, 0}};
    REQUIRE_EQ(clock_change_plan(168000000u, 16000000u, VDD_2V7_3V6, s), 3);
    CHECK_EQ(s[0].kind, STEP_SWITCH_CLOCK);
    CHECK_EQ(s[0].value, 16000000u);
    CHECK_EQ(s[1].kind, STEP_SET_LATENCY);
    CHECK_EQ(s[1].value, 0);
    CHECK_EQ(s[2].kind, STEP_VERIFY_LATENCY);
}

TEST(same_wait_states_needs_only_the_switch) {
    step_t s[3] = {{0, 0}, {0, 0}, {0, 0}};
    REQUIRE_EQ(clock_change_plan(150000000u, 168000000u, VDD_2V4_2V7, s), 1);
    CHECK_EQ(s[0].kind, STEP_SWITCH_CLOCK);
    CHECK_EQ(s[0].value, 168000000u);
    CHECK_EQ(clock_change_plan(16000000u, 200000000u, VDD_2V7_3V6, s), 0);
}
