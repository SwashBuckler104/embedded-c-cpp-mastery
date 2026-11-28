// false_sharing.cpp - two threads each increment their OWN counter. When the
// counters share a 64-byte cache line, every write by one core invalidates
// the line in the other core's cache, and the "independent" loops slow down
// many times. Padding each counter to its own line removes the effect.
// Only the results are asserted; timings are printed (they vary by machine).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>

#include "emb_test.h"

struct Packed {
    std::atomic<std::uint64_t> a{0};
    std::atomic<std::uint64_t> b{0}; // same cache line as a
};

struct Padded {
    alignas(64) std::atomic<std::uint64_t> a{0};
    alignas(64) std::atomic<std::uint64_t> b{0}; // its own cache line
};

template <typename Counters>
static double run_ms(Counters& c, int iters) {
    const auto t0 = std::chrono::steady_clock::now();
    std::thread t1([&] {
        for (int i = 0; i < iters; ++i) {
            c.a.fetch_add(1, std::memory_order_relaxed);
        }
    });
    std::thread t2([&] {
        for (int i = 0; i < iters; ++i) {
            c.b.fetch_add(1, std::memory_order_relaxed);
        }
    });
    t1.join();
    t2.join();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

TEST(padding_separates_cache_lines) {
    static_assert(sizeof(Padded) >= 128, "each counter on its own line");
    // static, not local: GCC's ASan "fake stack" (use-after-return detection)
    // does not honour alignas(64) for locals, and UBSan then rightly reports a
    // misaligned access. Static storage always gets the requested alignment.
    static Packed packed;
    static Padded padded;
    constexpr int kIters = 2000000;
    const double shared_ms = run_ms(packed, kIters);
    const double padded_ms = run_ms(padded, kIters);
    std::printf("same cache line: %.1f ms, separate lines: %.1f ms\n", shared_ms, padded_ms);
    CHECK_EQ(packed.a.load() + packed.b.load(), 2u * kIters);
    CHECK_EQ(padded.a.load() + padded.b.load(), 2u * kIters);
}
