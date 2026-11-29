#ifndef PARALLEL_FRAMES_HPP
#define PARALLEL_FRAMES_HPP
#include <cstddef>
#include <cstdint>

constexpr std::size_t kWorkers = 4;

struct FrameStats {
    std::int64_t sum;   // sum of all samples in the frame
    std::int32_t peak;  // largest sample in the frame
};

// Provided by the caller (the test). Called exactly once per frame, in frame order, with no
// worker touching that frame's data concurrently.
void on_frame_done(std::size_t frame, const FrameStats& stats);

// samples: n_frames frames of n_per_frame samples each, back to back. n_per_frame is a multiple
// of kWorkers. Start kWorkers threads; worker w handles slice w of every frame; per-frame results
// are combined and reported through on_frame_done before any worker starts the next frame.
void process_frames(const std::int32_t* samples, std::size_t n_frames, std::size_t n_per_frame);
#endif
