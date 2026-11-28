#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Something unrelated that uses the stack between request and completion. */
static unsigned unrelated_work(unsigned n) {
    volatile uint8_t scratch[64];
    for (unsigned i = 0; i < sizeof scratch; i++) {
        scratch[i] = (uint8_t)(n + i);
    }
    return scratch[n % 64u];
}

TEST(reading_survives_until_completion) {
    CHECK(app_request_reading());
    (void)unrelated_work(7);
    const uint8_t frame[4] = {0xAA, 0x12, 0x34, 0x12 ^ 0x34};
    uart_rx_complete_isr(frame, sizeof frame);
    (void)unrelated_work(9);
    uint16_t v = 0;
    CHECK(app_poll_reading(&v));
    CHECK_EQ(v, 0x1234);
}

TEST(not_ready_until_isr) {
    CHECK(app_request_reading());
    uint16_t v = 0;
    CHECK(!app_poll_reading(&v));
    const uint8_t frame[4] = {0xAA, 0x00, 0x2A, 0x2A};
    uart_rx_complete_isr(frame, sizeof frame);
    CHECK(app_poll_reading(&v));
    CHECK_EQ(v, 42);
}
