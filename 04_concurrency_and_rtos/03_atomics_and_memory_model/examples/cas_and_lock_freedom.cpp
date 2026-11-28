// cas_and_lock_freedom.cpp - compare-and-swap is the universal building
// block: read the current value, compute a new one, and install it only if
// nobody changed it in between; otherwise retry with the fresh value.
// Also: which atomic sizes are lock-free on this target?
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <vector>

#include "emb_test.h"

static void atomic_max(std::atomic<std::int32_t>& a, std::int32_t v) {
    std::int32_t cur = a.load(std::memory_order_relaxed);
    // compare_exchange_weak may fail spuriously (LL/SC on ARM); the loop absorbs that.
    // On failure it reloads `cur` with the current value for us.
    while (cur < v && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {
    }
}

TEST(cas_loop_maximum) {
    std::atomic<std::int32_t> peak{INT32_MIN};
    std::vector<std::thread> ts;
    for (int t = 0; t < 4; ++t) {
        ts.emplace_back([&peak, t] {
            for (std::int32_t i = 0; i < 50000; ++i) {
                atomic_max(peak, (i * 7 + t * 13) % 100003);
            }
        });
    }
    for (auto& th : ts) {
        th.join();
    }
    CHECK_EQ(peak.load(), 100002);
}

struct Big {
    std::uint64_t a, b, c;
};

TEST(lock_free_query) {
    std::printf("lock-free: int %d, int64 %d, pointer %d, 24-byte struct %d\n",
                std::atomic<int>::is_always_lock_free, std::atomic<std::int64_t>::is_always_lock_free,
                std::atomic<void*>::is_always_lock_free, std::atomic<Big>::is_always_lock_free);
    CHECK(std::atomic<int>::is_always_lock_free);
    CHECK(!std::atomic<Big>::is_always_lock_free); // implemented with a hidden lock (libatomic)
}
