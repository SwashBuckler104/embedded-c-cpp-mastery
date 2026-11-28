/* main_test.c - a second translation unit using the module only through its
 * header. It may even define its own `s_count`: internal linkage means the two
 * never collide. */
#include "emb_test.h"
#include "sensor.h"

static uint32_t s_count = 12345; /* unrelated to sensor.c's s_count */

TEST(module_through_public_api) {
    sensor_init();
    sensor_push(10);
    sensor_push(20);
    CHECK_EQ(sensor_average(), 15);
    for (int16_t i = 0; i < 4; i++) {
        sensor_push(100);
    }
    CHECK_EQ(sensor_average(), 100);
    CHECK_EQ(g_sensor_samples_total, 6);
    CHECK_EQ(s_count, 12345);
}
