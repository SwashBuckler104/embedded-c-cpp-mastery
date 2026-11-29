/*
 * The C++20 synchronisation library:
 *
 *   std::counting_semaphore<Max>  acquire()/release(), try_acquire_for()
 *   std::binary_semaphore         counting_semaphore<1>
 *   std::latch                    one-shot countdown: count_down(), wait(); can't be reset
 *   std::barrier<Completion>      reusable: arrive_and_wait() per phase; the completion
 *                                 function runs once per phase, before anyone is released
 *   std::shared_mutex             read-write lock: shared_lock / unique_lock
 *
 *   phase k   worker0 ─┐
 *             worker1 ─┼─► barrier ─► completion() ─► all released into phase k+1
 *             worker2 ─┘
 */
#include <array>
#include <barrier>
#include <cstdint>
#include <latch>
#include <mutex>
#include <semaphore>
#include <shared_mutex>
#include <thread>

#include "emb_test.h"

TEST(latch_releases_everyone_at_once) {
    constexpr int kWorkers = 3;
    std::latch ready(kWorkers + 1);  // workers plus the main thread
    std::array<int, kWorkers> started{};
    std::array<std::thread, kWorkers> t;
    for (int i = 0; i < kWorkers; ++i) {
        t[static_cast<std::size_t>(i)] = std::thread([&, i] {
            ready.arrive_and_wait();  // nobody starts until all are created
            started[static_cast<std::size_t>(i)] = 1;
        });
    }
    ready.arrive_and_wait();
    for (auto& th : t) {
        th.join();
    }
    CHECK_EQ(started[0] + started[1] + started[2], 3);
}

TEST(barrier_runs_the_completion_once_per_phase) {
    constexpr int kWorkers = 4;
    constexpr int kPhases = 50;
    std::array<std::int64_t, kWorkers> partial{};
    std::int64_t total = 0;
    int completions = 0;
    // The completion runs on one of the arriving threads while the others are blocked, so it
    // may touch every worker's data without a lock.
    std::barrier sync(kWorkers, [&]() noexcept {
        for (const std::int64_t p : partial) {
            total += p;
        }
        ++completions;
    });
    std::array<std::thread, kWorkers> t;
    for (int i = 0; i < kWorkers; ++i) {
        t[static_cast<std::size_t>(i)] = std::thread([&, i] {
            for (int ph = 0; ph < kPhases; ++ph) {
                partial[static_cast<std::size_t>(i)] = ph * 10 + i;  // this phase's result
                sync.arrive_and_wait();
            }
        });
    }
    for (auto& th : t) {
        th.join();
    }
    CHECK_EQ(completions, kPhases);
    // sum over phases of (40 * ph + 0 + 1 + 2 + 3)
    CHECK_EQ(total, 40 * (kPhases * (kPhases - 1) / 2) + 6 * kPhases);
}

TEST(semaphore_as_a_resource_count) {
    std::counting_semaphore<4> slots(2);
    CHECK(slots.try_acquire());
    CHECK(slots.try_acquire());
    CHECK(!slots.try_acquire());  // both taken
    slots.release(2);
    CHECK(slots.try_acquire());
    slots.release();
}

TEST(shared_mutex_for_readers_and_writers) {
    std::shared_mutex m;
    std::int32_t value = 0;
    std::thread writer([&] {
        for (std::int32_t i = 1; i <= 1000; ++i) {
            std::unique_lock lock(m);  // exclusive
            value = i;
        }
    });
    std::int32_t last = 0;
    bool monotonic = true;
    for (int i = 0; i < 1000; ++i) {
        std::shared_lock lock(m);  // shared
        if (value < last) {
            monotonic = false;
        }
        last = value;
    }
    writer.join();
    CHECK(monotonic);
    CHECK_EQ(value, 1000);
}
