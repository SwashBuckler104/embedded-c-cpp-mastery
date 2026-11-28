// spsc_ring.cpp - the same SPSC ring as a C++ template: capacity and element
// type are compile-time parameters, storage is inline (no heap), and
// alignas(64) keeps the producer's and consumer's indices on separate cache
// lines (no false sharing on multicore; harmless on an MCU).
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <thread>

#include "emb_test.h"

template <typename T, std::size_t N>
class SpscQueue {
    static_assert(N >= 2 && (N & (N - 1)) == 0, "capacity must be a power of two");

public:
    bool push(const T& item) {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        if (head - tail_.load(std::memory_order_acquire) == N) {
            return false;
        }
        buf_[head & (N - 1)] = item;
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    std::optional<T> pop() {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire)) {
            return std::nullopt;
        }
        T item = buf_[tail & (N - 1)];
        tail_.store(tail + 1, std::memory_order_release);
        return item;
    }

    static constexpr std::size_t capacity() { return N; }

private:
    std::array<T, N> buf_{};
    alignas(64) std::atomic<std::size_t> head_{0};
    alignas(64) std::atomic<std::size_t> tail_{0};
};

struct ImuSample {
    std::uint32_t stamp;
    std::int16_t gyro[3];
};

TEST(cpp_spsc_transfers_structs) {
    static SpscQueue<ImuSample, 64> q;
    constexpr std::uint32_t kCount = 200000;
    std::thread producer([] {
        for (std::uint32_t i = 1; i <= kCount; ++i) {
            const ImuSample s{i, {static_cast<std::int16_t>(i & 0x7FFF), 0, 0}};
            while (!q.push(s)) {
                std::this_thread::yield();
            }
        }
    });
    std::uint32_t expect = 1;
    int bad = 0;
    while (expect <= kCount) {
        if (auto s = q.pop()) {
            bad += (s->stamp != expect) ||
                   (s->gyro[0] != static_cast<std::int16_t>(expect & 0x7FFF));
            ++expect;
        }
    }
    producer.join();
    CHECK_EQ(bad, 0);
}
