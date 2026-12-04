/*
 * timeline_fence.cpp - "is job 41 done?" becomes "completed >= 41"
 *
 * A timeline fence: the CPU numbers its submissions 1, 2, 3, ..., and the accelerator
 * publishes the number of the last job it completed. Checking any job is one atomic load
 * and a compare: no per-job flag to allocate or reset. GPU and accelerator APIs offer the
 * same idea under names like timeline semaphores, fence values and sync points.
 *
 *   CPU:    submit -> fences 1, 2, 3, 4, 5 ...
 *   accel:  completed  0 -> 1 -> 2 -> 3              (release store after each job)
 *   CPU:    wait(3): until completed >= 3 (acquire load), then read job 3's output
 *
 * One counter works only if jobs complete in order; engines that finish out of order keep
 * one counter per queue.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g -pthread timeline_fence.cpp -o timeline_fence && ./timeline_fence
 */
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>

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

static bool output_ok(const Accelerator& acc, std::uint64_t fence) {
    return acc.output(fence) == static_cast<std::uint32_t>(fence * fence + 1);
}

int main() {
    std::printf("--- 1. 3000 jobs, each checked through its fence ---\n");
    constexpr std::uint64_t kJobs = 3000;
    Accelerator acc;
    std::thread device([&] { acc.run(kJobs); });
    unsigned wrong = 0;
    std::uint64_t next_to_check = 1;
    for (std::uint32_t i = 1; i <= kJobs; ++i) {
        // A slot may be reused only after its result was read: at most kQueue jobs between
        // the oldest unread result and the next submission.
        if (i - next_to_check >= kQueue) {
            acc.wait(next_to_check);
            wrong += output_ok(acc, next_to_check) ? 0u : 1u;
            ++next_to_check;
        }
        acc.submit(i);
    }
    while (next_to_check <= kJobs) {
        acc.wait(next_to_check);
        wrong += output_ok(acc, next_to_check) ? 0u : 1u;
        ++next_to_check;
    }
    device.join();
    std::printf("%u wrong outputs  (each read only after completed >= its fence)\n", wrong);

    std::printf("\n--- 2. One compare answers \"is it done?\" for any job ---\n");
    std::printf("done(1) = %s, done(%d) = %s, done(%d) = %s  (completed is now %d)\n",
                acc.done(1) ? "yes" : "no", static_cast<int>(kJobs),
                acc.done(kJobs) ? "yes" : "no", static_cast<int>(kJobs + 1),
                acc.done(kJobs + 1) ? "yes" : "no", static_cast<int>(kJobs));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. 3000 jobs, each checked through its fence ---
 *   0 wrong outputs  (each read only after completed >= its fence)
 *
 *   --- 2. One compare answers "is it done?" for any job ---
 *   done(1) = yes, done(3000) = yes, done(3001) = no  (completed is now 3000)
 */
