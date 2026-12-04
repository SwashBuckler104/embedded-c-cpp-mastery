/*
 * Solution 07 - Parallel per-frame processing with `std::barrier`
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.cpp -o solution && ./solution
 */

#include <algorithm>
#include <array>
#include <barrier>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <thread>
#include <vector>

constexpr std::size_t kWorkers = 4;

struct FrameStats {
    std::int64_t sum;   // sum of all samples in the frame
    std::int32_t peak;  // largest sample in the frame
};

// Provided by the caller (the checks). Called exactly once per frame, in frame order, with no
// worker touching that frame's data concurrently.
void on_frame_done(std::size_t frame, const FrameStats& stats);

/* ===================== SOLUTION ===================== */

// samples: n_frames frames of n_per_frame samples each, back to back. n_per_frame is a multiple
// of kWorkers. Start kWorkers threads; worker w handles slice w of every frame; per-frame results
// are combined and reported through on_frame_done before any worker starts the next frame.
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

/* ============ CHECKS (same as exercise.cpp) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_every_frame_reported_once_in_order_with_correct_stats(void) {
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

    if (!check_eq((uintmax_t)g_frames.size(), (uintmax_t)kFrames, __LINE__)) return;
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
    check_eq((uintmax_t)wrong, 0, __LINE__);
}

static void test_all_negative_frame(void) {
    constexpr std::size_t kPer = 8;
    const std::int32_t data[kPer] = {-9, -3, -7, -4, -8, -5, -6, -10};
    g_reported.clear();
    g_frames.clear();
    process_frames(data, 1, kPer);
    if (!check_eq((uintmax_t)g_reported.size(), 1u, __LINE__)) return;
    check_eq((uintmax_t)g_reported[0].sum, (uintmax_t)(-52), __LINE__);
    check_eq((uintmax_t)g_reported[0].peak, (uintmax_t)(-3), __LINE__);
}

int main(void) {
    run("every frame reported once in order with correct stats",
        test_every_frame_reported_once_in_order_with_correct_stats);
    run("all negative frame", test_all_negative_frame);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
