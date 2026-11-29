#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(loopback) {
    uint8_t req[8];
    REQUIRE_EQ(modbus_read_holding(0x01, 0x0000, 10, req), 8u);
    CHECK(modbus_frame_ok(req, 8));
    req[3] ^= 0x01u;
    CHECK(!modbus_frame_ok(req, 8));
    CHECK(!modbus_frame_ok(req, 3));
}

TEST(crc_check_value) {
    CHECK_EQ(modbus_crc16((const uint8_t *)"123456789", 9), 0x4B37u);
}

TEST(requests_match_real_devices) {
    uint8_t req[8];
    modbus_read_holding(0x11, 0x006B, 3, req);
    static const uint8_t want1[] = {0x11, 0x03, 0x00, 0x6B, 0x00, 0x03, 0x76, 0x87};
    CHECK_MEM(req, want1, 8);
    modbus_read_holding(0x01, 0x0000, 10, req);
    static const uint8_t want2[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x0A, 0xC5, 0xCD};
    CHECK_MEM(req, want2, 8);
}

TEST(replies_from_real_devices_are_accepted) {
    /* a reply with three registers: 0xAE41, 0x5652, 0x4340 */
    static const uint8_t reply[] = {0x11, 0x03, 0x06, 0xAE, 0x41, 0x56, 0x52, 0x43, 0x40, 0x49, 0xAD};
    CHECK(modbus_frame_ok(reply, sizeof reply));
    /* a write-single-register echo */
    static const uint8_t echo[] = {0x01, 0x06, 0x00, 0x01, 0x00, 0x03, 0x98, 0x0B};
    CHECK(modbus_frame_ok(echo, sizeof echo));
    uint8_t bad[sizeof reply];
    memcpy(bad, reply, sizeof bad);
    bad[5] ^= 0x80u;
    CHECK(!modbus_frame_ok(bad, sizeof bad));
}
