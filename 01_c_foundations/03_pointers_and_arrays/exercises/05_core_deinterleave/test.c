#include "api.h"
#include "emb_test.h"

TEST(deinterleave_three_channels) {
    const int16_t in[] = {10, 20, 30, 11, 21, 31, 12, 22, 32, 13, 23, 33};
    int16_t out[4] = {0};
    CHECK_EQ(deinterleave(in, 4, 3, 1, out), 4);
    CHECK_EQ(out[0], 20);
    CHECK_EQ(out[3], 23);
    CHECK_EQ(deinterleave(in, 4, 3, 2, out), 4);
    CHECK_EQ(out[2], 32);
}

TEST(deinterleave_exact_buffer_end) {
    /* Exact-size array: ASan flags any read past its end. */
    enum { FRAMES = 5, CH = 4 };
    static const int16_t in[FRAMES * CH] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
                                            10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    int16_t out[FRAMES];
    CHECK_EQ(deinterleave(in, FRAMES, CH, 0, out), FRAMES);
    CHECK_EQ(out[4], 16);
    CHECK_EQ(deinterleave(in, FRAMES, CH, 3, out), FRAMES);
    CHECK_EQ(out[4], 19);
}

TEST(deinterleave_invalid_channel) {
    const int16_t in[] = {1, 2};
    int16_t out[2] = {77, 77};
    CHECK_EQ(deinterleave(in, 1, 2, 2, out), 0);
    CHECK_EQ(deinterleave(in, 1, 0, 0, out), 0);
    CHECK_EQ(out[0], 77);
}

TEST(deinterleave_single_channel_and_zero_frames) {
    const int16_t in[] = {5, 6, 7};
    int16_t out[3] = {0};
    CHECK_EQ(deinterleave(in, 3, 1, 0, out), 3);
    CHECK_EQ(out[2], 7);
    CHECK_EQ(deinterleave(in, 0, 1, 0, out), 0);
}
