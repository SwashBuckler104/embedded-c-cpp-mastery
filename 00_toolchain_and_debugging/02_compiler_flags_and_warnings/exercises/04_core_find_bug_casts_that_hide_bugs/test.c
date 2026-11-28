#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(short_string) {
    uint8_t buf[16];
    CHECK_EQ(tlv_put_string(buf, sizeof buf, 0x21, "imu0"), 6);
    CHECK_EQ(buf[0], 0x21);
    CHECK_EQ(buf[1], 4);
    CHECK_MEM(buf + 2, "imu0", 4);
}

TEST(exact_fit_and_too_small) {
    uint8_t buf[6];
    CHECK_EQ(tlv_put_string(buf, 6, 1, "abcd"), 6);
    CHECK_EQ(tlv_put_string(buf, 5, 1, "abcd"), 0);
    CHECK_EQ(tlv_put_string(buf, 1, 1, ""), 0);
    CHECK_EQ(tlv_put_string(buf, 2, 1, ""), 2);
}

TEST(longest_allowed_and_too_long) {
    static uint8_t buf[512];
    char s[301];
    memset(s, 'd', 255);
    s[255] = '\0';
    CHECK_EQ(tlv_put_string(buf, sizeof buf, 7, s), 257);
    CHECK_EQ(buf[1], 255);
    memset(s, 'd', 300);
    s[300] = '\0';
    CHECK_EQ(tlv_put_string(buf, sizeof buf, 7, s), 0); /* must not truncate to 44 */
}

TEST(huge_capacity_is_not_negative) {
    static uint8_t buf[64];
    /* The caller streams into a large mapped region and passes its size. */
    CHECK_EQ(tlv_put_string(buf, SIZE_MAX, 3, "ok"), 4);
    CHECK_EQ(tlv_put_string(buf, (size_t)INT32_MAX + 10u, 3, "ok"), 4);
}
