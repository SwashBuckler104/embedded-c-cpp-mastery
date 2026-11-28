#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

#include "blocking_queue.hpp"
#include "emb_test.h"

using namespace std::chrono_literals;

TEST(producers_consumers_exact_sum) {
    BlockingQueue<std::uint32_t, 4> q;
    std::atomic<std::uint64_t> sum{0};
    std::atomic<std::uint32_t> n{0};
    std::vector<std::thread> consumers;
    for (int c = 0; c < 2; ++c) {
        consumers.emplace_back([&] {
            while (auto v = q.pop()) {
                sum += *v;
                ++n;
            }
        });
    }
    std::vector<std::thread> producers;
    for (std::uint32_t p = 0; p < 3; ++p) {
        producers.emplace_back([&q, p] {
            for (std::uint32_t i = 1; i <= 10000; ++i) {
                (void)q.push(p * 10000 + i);
            }
        });
    }
    for (auto& t : producers) {
        t.join();
    }
    q.close();
    for (auto& t : consumers) {
        t.join();
    }
    CHECK_EQ(n.load(), 30000u);
    CHECK_EQ(sum.load(), 30000ull * 30001ull / 2ull);
}

TEST(timed_pop_times_out) {
    BlockingQueue<int, 2> q;
    const auto t0 = std::chrono::steady_clock::now();
    CHECK(!q.pop_for(20ms).has_value());
    CHECK(std::chrono::steady_clock::now() - t0 >= 15ms);
    CHECK(q.push(5));
    auto v = q.pop_for(20ms);
    CHECK(v.has_value() && *v == 5);
}

TEST(move_only_and_close) {
    BlockingQueue<std::unique_ptr<int>, 2> q;
    CHECK(q.push(std::make_unique<int>(42)));
    CHECK_EQ(q.size(), 1u);
    q.close();
    CHECK(!q.push(std::make_unique<int>(1)));
    auto v = q.pop(); // still drains after close
    CHECK(v.has_value() && **v == 42);
    CHECK(!q.pop().has_value());
}
