#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Use a fair amount of stack, as the rest of the system would between
 * start-up and the first transfer. */
__attribute__((noinline)) static int32_t busy_elsewhere(int32_t seed) {
    volatile int32_t scratch[64];
    for (int i = 0; i < 64; i++) {
        scratch[i] = seed * i;
    }
    return scratch[63];
}

TEST(converts_samples_after_start) {
    spi_driver_t spi = {0};
    sensor_t s;
    memset(&s, 0, sizeof s);
    sensor_start(&spi, &s);
    CHECK_EQ(busy_elsewhere(77), 77 * 63);

    const uint8_t one_g[2] = {0x10, 0x0C}; /* 4108 counts: (4108 - 12) * 1000 / 4096 = 1000 */
    spi_transfer_complete(&spi, one_g, 2);
    CHECK_EQ(s.last_reading, 1000);

    const uint8_t minus_half_g[2] = {0xF8, 0x0C}; /* -2036: (-2048) * 1000 / 4096 = -500 */
    spi_transfer_complete(&spi, minus_half_g, 2);
    CHECK_EQ(s.last_reading, -500);
}
