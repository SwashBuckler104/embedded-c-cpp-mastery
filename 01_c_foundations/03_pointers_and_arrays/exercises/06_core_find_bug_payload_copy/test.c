#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(full_frame) {
    const uint8_t data[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const can_msg_t m = {0x123, 8, data};
    uint8_t dst[8] = {0};
    CHECK_EQ(copy_payload(&m, dst, sizeof dst), 8);
    CHECK_MEM(dst, data, 8);
}

TEST(short_frame_copies_only_len) {
    const uint8_t data[3] = {0xAA, 0xBB, 0xCC};
    const can_msg_t m = {0x7E8, 3, data};
    uint8_t dst[8];
    memset(dst, 0xEE, sizeof dst);
    CHECK_EQ(copy_payload(&m, dst, sizeof dst), 3);
    CHECK_MEM(dst, data, 3);
    CHECK_EQ(dst[3], 0xEE); /* nothing written past len */
}

TEST(empty_frame) {
    const can_msg_t m = {0x100, 0, NULL};
    uint8_t dst[8] = {0x55};
    CHECK_EQ(copy_payload(&m, dst, sizeof dst), 0);
    CHECK_EQ(dst[0], 0x55);
}

TEST(destination_smaller_than_payload) {
    const uint8_t data[6] = {9, 8, 7, 6, 5, 4};
    const can_msg_t m = {0x1, 6, data};
    uint8_t dst[4];
    CHECK_EQ(copy_payload(&m, dst, sizeof dst), 4);
    CHECK_EQ(dst[3], 6);
}
