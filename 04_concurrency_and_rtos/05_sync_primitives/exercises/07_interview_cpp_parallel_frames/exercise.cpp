/*
 * Exercise 07 - interview (30 min) - Parallel per-frame processing with `std::barrier`
 *
 * "Four threads process each camera frame in slices. After each frame, combine their results
 * and publish them, then start the next frame. Write it." This is the barrier-with-completion
 * pattern, and C++20 has it built in:
 *
 *     std::barrier sync(kWorkers, []() noexcept {
 *         // runs once per phase, before anyone continues
 *     });
 *     sync.arrive_and_wait();
 *
 *     constexpr std::size_t kWorkers = 4;
 *     struct FrameStats { std::int64_t sum; std::int32_t peak; };
 *
 *     void on_frame_done(std::size_t frame, const FrameStats& stats);   // provided by the caller
 *     void process_frames(const std::int32_t* samples, std::size_t n_frames,
 *                         std::size_t n_per_frame);
 *
 * Requirements:
 *
 * - kWorkers threads; worker w processes slice w of every frame
 * - on_frame_done is called exactly once per frame, in frame order, while no worker is touching
 *   that frame's partial results (no locks needed in on_frame_done)
 * - no worker starts frame n+1 before frame n has been reported
 *
 * Implement it below.
 *
 * Follow-ups:
 *
 * 1. Why is it safe for the completion function to read every worker's partial result without a
 *    lock?
 * 2. How would you do the same with a std::latch? Why is that worse?
 * 3. The completion function must be noexcept. Why?
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

// samples: n_frames frames of n_per_frame samples each, back to back. n_per_frame is a multiple
// of kWorkers. Start kWorkers threads; worker w handles slice w of every frame; per-frame results
// are combined and reported through on_frame_done before any worker starts the next frame.
void process_frames(const std::int32_t* samples, std::size_t n_frames, std::size_t n_per_frame) {
    // TODO: kWorkers threads, a std::barrier with a completion function
    (void)samples;
    (void)n_frames;
    (void)n_per_frame;
    (void)kWorkers;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Keep a std::array<FrameStats, kWorkers> partial and a frame counter. Each worker writes only
 *    its own element, then calls arrive_and_wait(). The completion lambda combines and reports.
 *
 * 2. Initialise peak with std::numeric_limits<std::int32_t>::min(), not 0: frames can be all
 *    negative.
 *
 * 3. 1. Every worker's arrival happens-before the completion step, and the completion step
 *       happens-before any worker returns from arrive_and_wait. The barrier provides the
 *       synchronisation.
 *    2. A latch is single-use, so you'd need a new one per frame (and a way to hand it to every
 *       worker safely), plus a separate step to pick who combines the results. The barrier resets
 *       itself and runs the completion for you.
 *    3. The standard requires it: there's no sensible way to propagate an exception out of the
 *       completion step to all the waiting threads. (Under -fno-exceptions it's moot, but the
 *       requirement is part of the interface.)
 */
