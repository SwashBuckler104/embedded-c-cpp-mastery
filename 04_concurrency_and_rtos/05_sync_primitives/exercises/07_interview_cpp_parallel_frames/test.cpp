#include <cstdint>
#include <vector>

#include "api.hpp"
#include "emb_test.h"

static std::vector<FrameStats> g_reported;
static std::vector<std::size_t> g_frames;

void on_frame_done(std::size_t frame, const FrameStats& stats) {
    g_frames.push_back(frame);
    g_reported.push_back(stats);
}

static std::int32_t sample(std::size_t f, std::size_t i) {
    // deterministic, signed, with one obvious peak per frame
    const auto v = static_cast<std::int32_t>((f * 31u + i * 17u) % 1000u) - 500;
    return i == (f * 7u) % 64u ? 10000 + static_cast<std::int32_t>(f) : v;
}

TEST(every_frame_reported_once_in_order_with_correct_stats) {
    constexpr std::size_t kFrames = 60, kPer = 64;
    std::vector<std::int32_t> data(kFrames * kPer);
    for (std::size_t f = 0; f < kFrames; ++f) {
        for (std::size_t i = 0; i < kPer; ++i) {
            data[f * kPer + i] = sample(f, i);
        }
    }
    g_reported.clear();
    g_frames.clear();
    process_frames(data.data(), kFrames, kPer);

    REQUIRE_EQ(g_frames.size(), kFrames);
    int wrong = 0;
    for (std::size_t f = 0; f < kFrames; ++f) {
        std::int64_t sum = 0;
        for (std::size_t i = 0; i < kPer; ++i) {
            sum += data[f * kPer + i];
        }
        const FrameStats& r = g_reported[f];
        if (g_frames[f] != f || r.sum != sum || r.peak != 10000 + static_cast<std::int32_t>(f)) {
            ++wrong;
        }
    }
    CHECK_EQ(wrong, 0);
}

TEST(all_negative_frame) {
    constexpr std::size_t kPer = 8;
    const std::int32_t data[kPer] = {-9, -3, -7, -4, -8, -5, -6, -10};
    g_reported.clear();
    g_frames.clear();
    process_frames(data, 1, kPer);
    REQUIRE_EQ(g_reported.size(), 1u);
    CHECK_EQ(g_reported[0].sum, -52);
    CHECK_EQ(g_reported[0].peak, -3);
}
