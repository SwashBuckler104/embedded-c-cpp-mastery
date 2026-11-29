/*
 * A timeline fence: the CPU numbers its submissions, the accelerator reports
 * the number of the last job it completed. "Is job 41 done?" becomes
 * "completed >= 41", one atomic load, no per-job flag to allocate or reset.
 * GPU and accelerator APIs expose the same idea (timeline semaphores, fence
 * values, sync points).
 *
 *   CPU:   submit -> 1, 2, 3, 4, 5 ...            (submitted, CPU-only counter)
 *   accel: completed  0 ─► 1 ─► 2 ─► 3            (release store after each job)
 *   CPU:   wait(3): spin/sleep until completed >= 3 (acquire load), then read job 3's output
 *
 * Completion must be in order for a single counter to work; out-of-order
 * engines report per-queue counters.
 */
#include <array>
#include <atomic>
#include <cstdint>
#include <thread>

#include "emb_test.h"

namespace {

constexpr std::size_t kQueue = 16;

struct Job {
    std::uint32_t input;
    std::uint32_t output;
};

class Accelerator {
public:
    // CPU side
    std::uint64_t submit(std::uint32_t input) {
        const std::uint64_t id = ++submitted_;
        Job& j = jobs_[id % kQueue];
        j.input = input;
        head_.store(id, std::memory_order_release);  // doorbell
        return id;
    }
    bool done(std::uint64_t fence) const {
        return completed_.load(std::memory_order_acquire) >= fence;
    }
    void wait(std::uint64_t fence) const {
        while (!done(fence)) {
            std::this_thread::yield();
        }
    }
    std::uint32_t output(std::uint64_t fence) const { return jobs_[fence % kQueue].output; }

    // device side
    void run(std::uint64_t total) {
        for (std::uint64_t id = 1; id <= total; ++id) {
            while (head_.load(std::memory_order_acquire) < id) {
                std::this_thread::yield();
            }
            Job& j = jobs_[id % kQueue];
            j.output = j.input * j.input + 1u;
            completed_.store(id, std::memory_order_release);
        }
    }

private:
    std::array<Job, kQueue> jobs_{};
    std::uint64_t submitted_ = 0;  // CPU-only
    std::atomic<std::uint64_t> head_{0};
    std::atomic<std::uint64_t> completed_{0};
};

}  // namespace

TEST(fences_track_in_order_completion) {
    constexpr std::uint64_t kJobs = 3000;
    Accelerator acc;
    std::thread device([&] { acc.run(kJobs); });
    int wrong = 0;
    std::uint64_t next_to_check = 1;
    for (std::uint32_t i = 1; i <= kJobs; ++i) {
        // Never overwrite a job slot whose result hasn't been read yet: at most kQueue jobs
        // between the oldest unread result and the next submission.
        if (i - next_to_check >= kQueue) {
            acc.wait(next_to_check);
            if (acc.output(next_to_check) != static_cast<std::uint32_t>(next_to_check * next_to_check + 1)) {
                ++wrong;
            }
            ++next_to_check;
        }
        acc.submit(i);
    }
    while (next_to_check <= kJobs) {
        acc.wait(next_to_check);
        if (acc.output(next_to_check) != static_cast<std::uint32_t>(next_to_check * next_to_check + 1)) {
            ++wrong;
        }
        ++next_to_check;
    }
    device.join();
    CHECK_EQ(wrong, 0);
    CHECK(acc.done(kJobs));
}
