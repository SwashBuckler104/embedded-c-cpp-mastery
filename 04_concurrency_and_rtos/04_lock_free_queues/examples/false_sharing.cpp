/*
 * false_sharing.cpp - two threads, two separate counters, and still they slow each other down
 *
 * Caches move memory in 64-byte lines, not single bytes. When two counters sit in the same
 * line, every write by one core makes the other core's copy of that line invalid, so the
 * line bounces between the cores on every increment ("false sharing": no data is shared,
 * only the line). Putting each counter on its own line with alignas(64) removes the effect.
 *
 *   Packed:  | a b . . . . . . |            one 64-byte line, both cores fight over it
 *   Padded:  | a . . . . . . . | b . . . . . . . |   one line each, no fighting
 *
 * The timings change from run to run and machine to machine, so this file has no expected
 * output. The counts are always exact: false sharing costs speed, never correctness.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g -pthread false_sharing.cpp -o false_sharing && ./false_sharing
 */
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

struct Packed {
    std::atomic<unsigned long> a{0};
    std::atomic<unsigned long> b{0}; // 8 bytes after a: same cache line
};

struct Padded {
    alignas(64) std::atomic<unsigned long> a{0};
    alignas(64) std::atomic<unsigned long> b{0}; // starts a new cache line
};

// Thread 1 increments c.a, thread 2 increments c.b. Returns the wall time in milliseconds.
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
    const auto t1_end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1_end - t0).count();
}

// static, not local: GCC's ASan moves locals to a "fake stack" that ignores alignas(64).
static Packed s_packed;
static Padded s_padded;

int main() {
    std::printf("--- 1. Layout ---\n");
    std::printf("sizeof(Packed) = %zu  (both counters in one 64-byte line)\n", sizeof(Packed));
    std::printf("sizeof(Padded) = %zu  (each counter starts its own line)\n", sizeof(Padded));

    std::printf("\n--- 2. Same work, different speed ---\n");
    constexpr int kIters = 2000000;
    const double shared_ms = run_ms(s_packed, kIters);
    const double padded_ms = run_ms(s_padded, kIters);
    std::printf("same cache line:      %7.1f ms\n", shared_ms);
    std::printf("separate cache lines: %7.1f ms  (usually several times faster)\n", padded_ms);

    std::printf("\n--- 3. The results are exact either way ---\n");
    std::printf("packed a + b = %lu, padded a + b = %lu  (2 x %d each)\n",
                s_packed.a.load() + s_packed.b.load(), s_padded.a.load() + s_padded.b.load(),
                kIters);
    return 0;
}
