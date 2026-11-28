// store_buffering_litmus.cpp - the "SB" litmus test that separates seq_cst
// from weaker orderings:
//
//   thread A: x = 1; r1 = y;        thread B: y = 1; r2 = x;
//
// With memory_order_seq_cst, a single total order of all four operations
// exists, so at least one thread sees the other's store: (r1, r2) == (0, 0)
// is IMPOSSIBLE. With release/acquire or relaxed, each store can sit in its
// core's store buffer while the other core's load runs, and (0, 0) is allowed
// (and is observed on real x86 and ARM hardware). Dekker's and Peterson's
// mutual-exclusion algorithms need exactly the seq_cst guarantee.
//
// Built at -O2 even in debug presets: at -O0 the extra loads and stores
// around every atomic shrink the race window until (0, 0) is rarely seen.
// EMB-COMPILE-OPTIONS: -O2
#include <atomic>
#include <cstdio>
#include <thread>

#include "emb_test.h"

// Two workers are released by the same "go" counter so their stores and
// loads really overlap; the main thread resets x and y and collects results.
template <std::memory_order Store, std::memory_order Load>
static int count_both_zero(int iterations) {
    std::atomic<int> x{0};
    std::atomic<int> y{0};
    std::atomic<int> go{0};
    std::atomic<int> done_a{0};
    std::atomic<int> done_b{0};
    int r1 = 0; // each written by one worker, read by main after acquiring its done flag
    int r2 = 0;
    std::thread a([&] {
        for (int i = 1; i <= iterations; ++i) {
            while (go.load(std::memory_order_acquire) != i) {
            }
            x.store(1, Store);
            r1 = y.load(Load);
            done_a.store(i, std::memory_order_release);
        }
    });
    std::thread b([&] {
        for (int i = 1; i <= iterations; ++i) {
            while (go.load(std::memory_order_acquire) != i) {
            }
            y.store(1, Store);
            r2 = x.load(Load);
            done_b.store(i, std::memory_order_release);
        }
    });
    int both_zero = 0;
    for (int i = 1; i <= iterations; ++i) {
        x.store(0, std::memory_order_relaxed);
        y.store(0, std::memory_order_relaxed);
        go.store(i, std::memory_order_release);
        while (done_a.load(std::memory_order_acquire) != i ||
               done_b.load(std::memory_order_acquire) != i) {
        }
        both_zero += (r1 == 0 && r2 == 0);
    }
    a.join();
    b.join();
    return both_zero;
}

TEST(seq_cst_forbids_both_zero) {
    constexpr int kIter = 50000;
    const int sc = count_both_zero<std::memory_order_seq_cst, std::memory_order_seq_cst>(kIter);
    const int ra = count_both_zero<std::memory_order_release, std::memory_order_acquire>(kIter);
    std::printf("(r1,r2)==(0,0): seq_cst %d times, release/acquire %d times (of %d)\n", sc, ra,
                kIter);
    CHECK_EQ(sc, 0); // guaranteed by the memory model
    // ra > 0 is allowed and is commonly observed on x86 and ARM; it is only printed
}
