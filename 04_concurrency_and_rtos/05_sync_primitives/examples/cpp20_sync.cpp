/*
 * cpp20_sync.cpp - the C++20 synchronisation tools: latch, barrier, semaphore, shared_mutex
 *
 *   std::latch               a one-shot countdown: count_down() / wait(); cannot be reset
 *   std::barrier             reusable: every thread calls arrive_and_wait() once per phase;
 *                            an optional completion function runs once per phase, before
 *                            anyone is released into the next one
 *   std::counting_semaphore  acquire() / release() permits; binary_semaphore holds one
 *   std::shared_mutex        a read-write lock: shared_lock for readers, unique_lock to write
 *
 *   phase k:  worker0 --+
 *             worker1 --+--> barrier --> completion() --> everyone starts phase k+1
 *             worker2 --+
 *
 * C++17 has only std::shared_mutex of these four; the others are new in C++20.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g -pthread cpp20_sync.cpp -o cpp20_sync && ./cpp20_sync
 */
#include <array>
#include <barrier>
#include <cstddef>
#include <cstdio>
#include <latch>
#include <mutex>
#include <semaphore>
#include <shared_mutex>
#include <thread>

int main() {
    std::printf("--- 1. A latch starts every worker at the same moment ---\n");
    constexpr std::size_t kWorkers = 3;
    std::latch ready(kWorkers + 1); // the workers plus the main thread
    std::array<int, kWorkers> started{};
    {
        std::array<std::jthread, kWorkers> t;
        for (std::size_t i = 0; i < kWorkers; ++i) {
            t[i] = std::jthread([&, i] {
                ready.arrive_and_wait(); // nobody starts until all have arrived
                started[i] = 1;
            });
        }
        ready.arrive_and_wait();
    }
    std::printf("workers started: %d  (all released together by the latch)\n",
                started[0] + started[1] + started[2]);

    std::printf("\n--- 2. A barrier runs its completion once per phase ---\n");
    constexpr std::size_t kThreads = 4;
    constexpr int kPhases = 50;
    std::array<long, kThreads> partial{};
    long total = 0;
    int completions = 0;
    // The completion runs while every worker is blocked in the barrier, so it may read all
    // the partial results without a lock.
    std::barrier sync(static_cast<std::ptrdiff_t>(kThreads), [&]() noexcept {
        for (const long p : partial) {
            total += p;
        }
        ++completions;
    });
    {
        std::array<std::jthread, kThreads> t;
        for (std::size_t i = 0; i < kThreads; ++i) {
            t[i] = std::jthread([&, i] {
                for (int ph = 0; ph < kPhases; ++ph) {
                    partial[i] = ph * 10 + static_cast<long>(i); // this phase's result
                    sync.arrive_and_wait();
                }
            });
        }
    }
    std::printf("completions = %d  (one per phase)\n", completions);
    std::printf("total = %ld  (sum over 50 phases of 40 * phase + 0 + 1 + 2 + 3)\n", total);

    std::printf("\n--- 3. A counting semaphore hands out a fixed number of permits ---\n");
    std::counting_semaphore<4> slots(2); // 2 permits, at most 4
    const bool first = slots.try_acquire();
    const bool second = slots.try_acquire();
    const bool third = slots.try_acquire();
    std::printf("try_acquire x3: %d %d %d  (only two permits exist)\n", first, second, third);
    slots.release(2);
    const bool again = slots.try_acquire();
    std::printf("after release(2): %d  (permits are back)\n", again);

    std::printf("\n--- 4. shared_mutex: readers share, the writer is alone ---\n");
    std::shared_mutex m;
    int value = 0;
    std::thread writer([&] {
        for (int i = 1; i <= 1000; ++i) {
            const std::unique_lock lock(m); // exclusive: no reader is inside
            value = i;
        }
    });
    int last = 0;
    bool went_backwards = false;
    for (int i = 0; i < 1000; ++i) {
        const std::shared_lock lock(m); // shared: other readers could hold it too
        if (value < last) {
            went_backwards = true;
        }
        last = value;
    }
    writer.join();
    std::printf("value = %d, ever went backwards: %s  (readers saw whole updates only)\n",
                value, went_backwards ? "yes" : "no");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A latch starts every worker at the same moment ---
 *   workers started: 3  (all released together by the latch)
 *
 *   --- 2. A barrier runs its completion once per phase ---
 *   completions = 50  (one per phase)
 *   total = 49300  (sum over 50 phases of 40 * phase + 0 + 1 + 2 + 3)
 *
 *   --- 3. A counting semaphore hands out a fixed number of permits ---
 *   try_acquire x3: 1 1 0  (only two permits exist)
 *   after release(2): 1  (permits are back)
 *
 *   --- 4. shared_mutex: readers share, the writer is alone ---
 *   value = 1000, ever went backwards: no  (readers saw whole updates only)
 */
