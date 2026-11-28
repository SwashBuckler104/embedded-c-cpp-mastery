#include "api.h"
#include "emb_test.h"

TEST(uptime_follows_ticks) {
    const uint32_t start = app_uptime_ms();
    for (int i = 0; i < 25; i++) {
        systick_handler();
    }
    CHECK_EQ(app_uptime_ms() - start, 25);
}
