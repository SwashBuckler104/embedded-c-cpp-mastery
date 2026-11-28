#include <cstdint>
#include <thread>

#include <unistd.h>

#include "emb_test.h"
#include "spsc_queue.hpp"

// An unimplemented queue makes the producer spin forever: fail, don't hang.
[[maybe_unused]] static const unsigned kWatchdog = alarm(30);

struct Frame {
    std::uint32_t seq;
    std::uint32_t crc;
};

TEST(capacity_and_order) {
    SpscQueue<int, 8> q;
    static_assert(SpscQueue<int, 8>::capacity() == 8);
    for (int i = 0; i < 8; ++i) {
        CHECK(q.try_push(i));
    }
    CHECK(!q.try_push(8));
    CHECK_EQ(q.size_approx(), 8u);
    for (int i = 0; i < 8; ++i) {
        auto v = q.try_pop();
        CHECK(v.has_value() && *v == i);
    }
    CHECK(!q.try_pop().has_value());
}

TEST(concurrent_frames) {
    static SpscQueue<Frame, 128> q;
    constexpr std::uint32_t kN = 300000;
    std::thread prod([] {
        for (std::uint32_t i = 1; i <= kN; ++i) {
            while (!q.try_push(Frame{i, i ^ 0xA5A5A5A5u})) {
                std::this_thread::yield();
            }
        }
    });
    std::uint32_t expect = 1;
    int bad = 0;
    while (expect <= kN) {
        if (auto f = q.try_pop()) {
            bad += (f->seq != expect) || (f->crc != (expect ^ 0xA5A5A5A5u));
            ++expect;
        }
    }
    prod.join();
    CHECK_EQ(bad, 0);
}
