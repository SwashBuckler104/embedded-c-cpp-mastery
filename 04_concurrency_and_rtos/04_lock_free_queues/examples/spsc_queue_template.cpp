/*
 * spsc_queue_template.cpp - the single-producer single-consumer ring as a C++ template
 *
 * Same algorithm as spsc_ring.c, but the element type and the capacity are template
 * parameters, so one definition serves bytes, IMU samples or CAN frames. The storage is a
 * std::array inside the object: no heap. alignas(64) puts the producer's index and the
 * consumer's index on different cache lines (see false_sharing.cpp).
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g -pthread spsc_queue_template.cpp -o spsc_queue_template && ./spsc_queue_template
 */
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <thread>

template <typename T, std::size_t N>
class SpscQueue {
    static_assert(N >= 2 && (N & (N - 1)) == 0, "capacity must be a power of two");

public:
    // Producer side only. Returns false when full.
    bool push(const T& item) {
        const std::size_t head = head_.load(std::memory_order_relaxed); // our own index
        if (head - tail_.load(std::memory_order_acquire) == N) {
            return false;
        }
        buf_[head & (N - 1)] = item;
        head_.store(head + 1, std::memory_order_release); // publish the filled slot
        return true;
    }

    // Consumer side only. Returns std::nullopt when empty.
    std::optional<T> pop() {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire)) {
            return std::nullopt;
        }
        T item = buf_[tail & (N - 1)];
        tail_.store(tail + 1, std::memory_order_release); // hand the slot back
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

static SpscQueue<ImuSample, 64> s_q; // static: alignas(64) members need a properly aligned home

int main() {
    std::printf("--- 1. The type and capacity are fixed at compile time ---\n");
    std::printf("capacity = %zu, sizeof(queue) = %zu  (inline storage + two padded indices)\n",
                s_q.capacity(), sizeof(s_q));

    std::printf("\n--- 2. 200000 structs cross between threads, in order ---\n");
    constexpr std::uint32_t kCount = 200000;
    std::thread producer([] {
        for (std::uint32_t i = 1; i <= kCount; ++i) {
            const ImuSample s{i, {static_cast<std::int16_t>(i & 0x7FFF), 0, 0}};
            while (!s_q.push(s)) {
                std::this_thread::yield(); // full: wait for the consumer
            }
        }
    });
    std::uint32_t expect = 1;
    unsigned bad = 0;
    while (expect <= kCount) {
        if (const auto s = s_q.pop()) {
            if (s->stamp != expect || s->gyro[0] != static_cast<std::int16_t>(expect & 0x7FFF)) {
                bad++;
            }
            ++expect;
        }
    }
    producer.join();
    std::printf("received %u samples, %u wrong  (each arrived whole and in order)\n",
                expect - 1, bad);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The type and capacity are fixed at compile time ---
 *   capacity = 64, sizeof(queue) = 896  (inline storage + two padded indices)
 *
 *   --- 2. 200000 structs cross between threads, in order ---
 *   received 200000 samples, 0 wrong  (each arrived whole and in order)
 */
