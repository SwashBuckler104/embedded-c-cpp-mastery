#include <algorithm>
#include <array>
#include <barrier>
#include <limits>
#include <thread>

#include "api.hpp"

void process_frames(const std::int32_t* samples, std::size_t n_frames, std::size_t n_per_frame) {
    std::array<FrameStats, kWorkers> partial{};
    std::size_t frame = 0;

    // The completion step runs once per phase, on one thread, after every worker has arrived and
    // before any is released: the one place where all partial results can be read without a lock.
    auto combine = [&]() noexcept {
        FrameStats total{0, std::numeric_limits<std::int32_t>::min()};
        for (const FrameStats& p : partial) {
            total.sum += p.sum;
            total.peak = std::max(total.peak, p.peak);
        }
        on_frame_done(frame, total);
        ++frame;
    };
    std::barrier sync(static_cast<std::ptrdiff_t>(kWorkers), combine);

    const std::size_t slice = n_per_frame / kWorkers;
    auto worker = [&](std::size_t w) {
        for (std::size_t f = 0; f < n_frames; ++f) {
            const std::int32_t* s = samples + f * n_per_frame + w * slice;
            FrameStats mine{0, std::numeric_limits<std::int32_t>::min()};
            for (std::size_t i = 0; i < slice; ++i) {
                mine.sum += s[i];
                mine.peak = std::max(mine.peak, s[i]);
            }
            partial[w] = mine;  // only this worker writes partial[w] in this phase
            sync.arrive_and_wait();
        }
    };

    std::array<std::thread, kWorkers> threads;
    for (std::size_t w = 0; w < kWorkers; ++w) {
        threads[w] = std::thread(worker, w);
    }
    for (std::thread& t : threads) {
        t.join();
    }
}
