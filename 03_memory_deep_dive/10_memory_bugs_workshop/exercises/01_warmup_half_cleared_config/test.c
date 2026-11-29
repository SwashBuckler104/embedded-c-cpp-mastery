#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(every_field_is_reset) {
    uart_cfg_t cfg;
    memset(&cfg, 0xFF, sizeof cfg); /* whatever was in RAM before */
    uart_cfg_reset(&cfg);
    CHECK_EQ(cfg.baud, 115200u);
    CHECK_EQ(cfg.parity, 0u);
    CHECK_EQ(cfg.stop_bits, 1u);
    CHECK_EQ(cfg.flow_control, 0u);
    CHECK_EQ(cfg.timeout_ms, 100u);
    for (size_t i = 0; i < sizeof cfg.name; i++) {
        REQUIRE_EQ(cfg.name[i], 0);
    }
}
