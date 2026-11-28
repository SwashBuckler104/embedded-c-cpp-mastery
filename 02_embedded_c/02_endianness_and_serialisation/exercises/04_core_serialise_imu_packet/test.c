#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static const imu_packet_t kPkt = {0x1234u, 0xDEADBEEFu, {-1, 300, -32768}, 25.5f};

TEST(exact_wire_bytes) {
    uint8_t out[IMU_WIRE_SIZE];
    REQUIRE_EQ(imu_pack(&kPkt, out, sizeof out), 18);
    /* 25.5f = 0x41CC0000 */
    const uint8_t want[17] = {0xA5, 0x12, 0x34, 0xDE, 0xAD, 0xBE, 0xEF, 0xFF, 0xFF,
                              0x01, 0x2C, 0x80, 0x00, 0x41, 0xCC, 0x00, 0x00};
    CHECK_MEM(out, want, 17);
    uint8_t x = 0;
    for (int i = 0; i < 17; i++) {
        x ^= want[i];
    }
    CHECK_EQ(out[17], x);
}

TEST(round_trip_at_odd_alignment) {
    uint8_t *raw = malloc(IMU_WIRE_SIZE + 1);
    REQUIRE(raw != NULL);
    uint8_t *buf = raw + 1;
    REQUIRE_EQ(imu_pack(&kPkt, buf, IMU_WIRE_SIZE), 18);
    imu_packet_t got;
    memset(&got, 0, sizeof got);
    CHECK(imu_unpack(buf, IMU_WIRE_SIZE, &got));
    CHECK_EQ(got.seq, kPkt.seq);
    CHECK_EQ(got.timestamp_us, kPkt.timestamp_us);
    CHECK_EQ(got.gyro[0], -1);
    CHECK_EQ(got.gyro[1], 300);
    CHECK_EQ(got.gyro[2], -32768);
    CHECK(got.temp_c == 25.5f);
    free(raw);
}

TEST(rejects_bad_input) {
    uint8_t buf[IMU_WIRE_SIZE];
    CHECK_EQ(imu_pack(&kPkt, buf, 17), 0);
    REQUIRE_EQ(imu_pack(&kPkt, buf, sizeof buf), 18);
    imu_packet_t got;
    CHECK(!imu_unpack(buf, 17, &got));
    buf[5] ^= 0x10u; /* corrupt one bit */
    CHECK(!imu_unpack(buf, sizeof buf, &got));
    buf[5] ^= 0x10u;
    buf[0] = 0x5A; /* bad sync */
    CHECK(!imu_unpack(buf, sizeof buf, &got));
}
