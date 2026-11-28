#include "api.h"
#include "emb_test.h"

TEST(without_crc) {
    CHECK_EQ(frame_length(0, 0x00), 4);
    CHECK_EQ(frame_length(10, 0x00), 14);
    CHECK_EQ(frame_length(10, 0x7F), 14); /* other flag bits don't matter */
}

TEST(with_crc) {
    CHECK_EQ(frame_length(0, FLAG_HAS_CRC), 6);
    CHECK_EQ(frame_length(10, FLAG_HAS_CRC), 16);
    CHECK_EQ(frame_length(250, 0xFF), 256);
}
