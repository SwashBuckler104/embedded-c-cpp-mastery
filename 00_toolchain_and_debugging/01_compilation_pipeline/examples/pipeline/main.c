/*
 * pipeline_test.c - the second translation unit. It only sees sensor.h's
 * declarations; the linker resolves sensor_read_mg and g_reads (shown as
 * "U" by nm on this file's object) to the definitions in sensor.o.
 */
#include "emb_test.h"
#include "sensor.h"

TEST(two_translation_units_linked_together) {
    g_reads = 0;
    CHECK_EQ(sensor_read_mg(), (251 - 12) * SENSOR_SCALE); /* kRaw[1] after the increment */
    CHECK_EQ(sensor_read_mg(), (249 - 12) * SENSOR_SCALE);
    CHECK_EQ(g_reads, 2);
}
