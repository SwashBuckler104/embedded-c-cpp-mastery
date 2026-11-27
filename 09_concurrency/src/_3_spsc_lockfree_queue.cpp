// 09_concurrency / _3_spsc_lockfree_queue
// Java equivalent: interThreadCommunication/ProducerConsumer.java
//
// The Java version uses synchronized + wait()/notifyAll(). Inside an ISR you
// can NEVER block or wait. The standard embedded answer is a lock-free
// Single-Producer Single-Consumer ring buffer:
//   - the ISR (producer) only writes `head_`
//   - main loop (consumer) only writes `tail_`
//   - acquire/release ordering makes the data visible before the index
// No locks, no disabling interrupts, O(1), wait-free.

#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <thread>

#include "emb/check.hpp"

template <typename T, std::size_t N>
class SpscQueue {
    static_assert((N & (N - 1)) == 0, "N must be a power of two (cheap wrap with a mask)");

public:
    // Producer side (e.g. UART RX interrupt). Never blocks.
    bool push(const T& item) {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        const std::size_t next = (head + 1) & (N - 1);
        // >>> SOLUTION: full if next == tail (acquire); else store item, then publish head with release
        if (next == tail_.load(std::memory_order_acquire)) {
            return false;   // full: drop and count an overrun
        }
        buf_[head] = item;
        head_.store(next, std::memory_order_release);
        return true;
        // <<< SOLUTION
    }

    // Consumer side (main loop / task).
    std::optional<T> pop() {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        // >>> SOLUTION: empty if tail == head (acquire); else read item, then publish tail with release
        if (tail == head_.load(std::memory_order_acquire)) {
            return std::nullopt;
        }
        T item = buf_[tail];
        tail_.store((tail + 1) & (N - 1), std::memory_order_release);
        return item;
        // <<< SOLUTION
    }

    // One slot is always left empty to tell "full" from "empty".
    static constexpr std::size_t capacity() { return N - 1; }

private:
    std::array<T, N> buf_{};
    // alignas avoids false sharing on multi-core hosts; harmless on an MCU.
    alignas(64) std::atomic<std::size_t> head_{0};
    alignas(64) std::atomic<std::size_t> tail_{0};
};

int main() {
    // Single-threaded behaviour first
    SpscQueue<uint8_t, 4> q;
    EMB_CHECK(q.capacity() == 3);
    EMB_CHECK(q.push(1) && q.push(2) && q.push(3));
    EMB_CHECK(!q.push(4));              // full
    EMB_CHECK(q.pop() == 1);
    EMB_CHECK(q.push(4));               // wrapped
    EMB_CHECK(q.pop() == 2 && q.pop() == 3 && q.pop() == 4);
    EMB_CHECK(!q.pop().has_value());

    // Now the real thing: "ISR" thread produces, "main loop" thread consumes.
    constexpr uint32_t kCount = 1'000'000;
    static SpscQueue<uint32_t, 256> channel;
    uint32_t overruns = 0;
    uint64_t sum = 0;
    bool in_order = true;

    std::thread isr([&overruns] {
        for (uint32_t v = 1; v <= kCount; ++v) {
            while (!channel.push(v)) {   // a real ISR would drop; we retry so the test is exact
                ++overruns;
            }
        }
    });
    std::thread main_loop([&sum, &in_order] {
        uint32_t expected = 1;
        while (expected <= kCount) {
            if (auto v = channel.pop()) {
                if (*v != expected) { in_order = false; }
                sum += *v;
                ++expected;
            }
        }
    });
    isr.join();
    main_loop.join();

    std::printf("transferred %u items, producer found queue full %u times\n", kCount,
                static_cast<unsigned>(overruns));
    EMB_CHECK(in_order);
    EMB_CHECK(sum == static_cast<uint64_t>(kCount) * (kCount + 1) / 2);

    return emb::report("09_concurrency/_3_spsc_lockfree_queue");
}
