/*
 * store_buffering_litmus.cpp - the one test that seq_cst passes and release/acquire fails
 *
 * Two threads each store to their own variable, then load the other's:
 *
 *   thread A: x = 1; r1 = y;          thread B: y = 1; r2 = x;
 *
 * Can both loads see 0? Each core has a store buffer: a store waits there for a while before
 * it reaches memory, and the core's next load does not wait for it. So each load can run
 * before the other core's store is visible, and (r1, r2) == (0, 0) happens on real x86 and
 * ARM chips. memory_order_seq_cst forbids it: all seq_cst operations form one global order,
 * so whichever store comes first is seen by the other thread's load. Release/acquire does
 * not give that guarantee. Lock algorithms built from plain flags (Dekker, Peterson) depend
 * on it.
 *
 * The output changes from run to run: the release/acquire count varies, the seq_cst count is
 * always 0. Built at -O2: at -O0 the extra code around each atomic shrinks the window.
 * EMB-EXTRA-FLAGS: -O2
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g -O2 -pthread store_buffering_litmus.cpp -o store_buffering_litmus && ./store_buffering_litmus
 */
#include <atomic>
#include <cstdio>
#include <thread>

// Runs the test `iterations` times and counts how often both loads saw 0. A shared "go"
// counter starts both workers at once each round, so their stores and loads really overlap.
template <std::memory_order Store, std::memory_order Load>
static int count_both_zero(int iterations) {
    std::atomic<int> x{0};
    std::atomic<int> y{0};
    std::atomic<int> go{0};
    std::atomic<int> done_a{0};
    std::atomic<int> done_b{0};
    int r1 = 0; // written by one worker, read by main after acquiring that worker's done flag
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
        both_zero += (r1 == 0 && r2 == 0) ? 1 : 0;
    }
    a.join();
    b.join();
    return both_zero;
}

int main() {
    constexpr int kIter = 50000;

    std::printf("--- 1. seq_cst: (0, 0) never happens ---\n");
    const int sc = count_both_zero<std::memory_order_seq_cst, std::memory_order_seq_cst>(kIter);
    std::printf("both zero %d times of %d  (always 0: one global order of all four operations)\n",
                sc, kIter);

    std::printf("\n--- 2. release/acquire: (0, 0) is allowed ---\n");
    const int ra = count_both_zero<std::memory_order_release, std::memory_order_acquire>(kIter);
    std::printf("both zero %d times of %d  (each store sat in its core's store buffer)\n", ra,
                kIter);
    return sc == 0 ? 0 : 1;
}
