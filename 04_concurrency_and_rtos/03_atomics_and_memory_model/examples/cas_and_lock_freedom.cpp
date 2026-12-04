/*
 * cas_and_lock_freedom.cpp - compare-and-swap: the building block of lock-free code
 *
 * Compare-and-swap (CAS) says: "if the value is still what I last read, replace it with my
 * new value; otherwise tell me what it is now". A CAS loop reads, computes, tries to install
 * the result, and retries with the fresh value if another thread got there first:
 *
 *   cur = load
 *   loop: new = f(cur); if CAS(expected = cur, desired = new) succeeds -> done
 *                       else cur now holds the other thread's value -> try again
 *
 * The second section asks which atomic sizes the CPU can update without a hidden lock.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g -pthread cas_and_lock_freedom.cpp -o cas_and_lock_freedom && ./cas_and_lock_freedom
 */
#include <atomic>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <vector>

// Raise `a` to at least `v`. There is no fetch_max in C++20, so build it from CAS.
static void atomic_max(std::atomic<int>& a, int v) {
    int cur = a.load(std::memory_order_relaxed);
    // compare_exchange_weak may fail even when nobody wrote (LDREX/STREX on ARM can lose its
    // reservation); the loop absorbs that. On failure it stores the current value into cur.
    while (cur < v && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {
    }
}

struct Big {
    std::uint64_t a, b, c; // 24 bytes: wider than any single atomic instruction on x86-64
};

int main() {
    std::printf("--- 1. A CAS loop computes a shared maximum ---\n");
    std::atomic<int> peak{INT_MIN};
    {
        std::vector<std::jthread> ts;
        for (int t = 0; t < 4; ++t) {
            ts.emplace_back([&peak, t] {
                for (int i = 0; i < 50000; ++i) {
                    atomic_max(peak, (i * 7 + t * 13) % 100003);
                }
            });
        }
    }
    std::printf("peak = %d  (the largest value any thread offered: 100002)\n", peak.load());

    std::printf("\n--- 2. Which atomics are lock-free on this target? ---\n");
    std::printf("std::atomic<int>     : %s\n",
                std::atomic<int>::is_always_lock_free ? "lock-free" : "uses a lock");
    std::printf("std::atomic<int64_t> : %s  (on a 32-bit MCU this can differ)\n",
                std::atomic<std::int64_t>::is_always_lock_free ? "lock-free" : "uses a lock");
    std::printf("std::atomic<void *>  : %s\n",
                std::atomic<void *>::is_always_lock_free ? "lock-free" : "uses a lock");
    std::printf("std::atomic<Big>     : %s  (24 bytes: a hidden lock in libatomic,\n",
                std::atomic<Big>::is_always_lock_free ? "lock-free" : "uses a lock");
    std::printf("  never safe inside an ISR)\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A CAS loop computes a shared maximum ---
 *   peak = 100002  (the largest value any thread offered: 100002)
 *
 *   --- 2. Which atomics are lock-free on this target? ---
 *   std::atomic<int>     : lock-free
 *   std::atomic<int64_t> : lock-free  (on a 32-bit MCU this can differ)
 *   std::atomic<void *>  : lock-free
 *   std::atomic<Big>     : uses a lock  (24 bytes: a hidden lock in libatomic,
 *     never safe inside an ISR)
 */
