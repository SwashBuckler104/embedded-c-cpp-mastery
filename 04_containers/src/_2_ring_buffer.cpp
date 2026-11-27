// 04_containers / _2_ring_buffer
// Java equivalent: queue/ArrayDequeWithQueueInterface.java, LinkedListAsQueue.java
//
// The ring (circular) buffer is the most important data structure in firmware:
// UART RX/TX buffers, log buffers, sample FIFOs. Fixed memory, O(1) push/pop,
// never allocates. (For the interrupt-safe version see 09_concurrency.)

#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>

#include "emb/check.hpp"

template <typename T, std::size_t N>
class RingBuffer {
    static_assert(N > 0);

public:
    // Java Queue.offer(): returns false when full instead of throwing.
    bool push(const T& item) {
        // >>> SOLUTION: reject if full, else write at head_ and advance
        if (full()) {
            return false;
        }
        buf_[head_] = item;
        head_ = (head_ + 1) % N;
        ++size_;
        return true;
        // <<< SOLUTION
    }

    // Overwrite the oldest element when full (typical for log/history buffers).
    void push_overwrite(const T& item) {
        if (full()) {
            tail_ = (tail_ + 1) % N;
            --size_;
        }
        push(item);
    }

    // Java Queue.poll(): empty optional instead of null.
    std::optional<T> pop() {
        // >>> SOLUTION: return nullopt if empty, else read at tail_ and advance
        if (empty()) {
            return std::nullopt;
        }
        T item = buf_[tail_];
        tail_ = (tail_ + 1) % N;
        --size_;
        return item;
        // <<< SOLUTION
    }

    // Java Queue.peek()
    std::optional<T> peek() const {
        if (empty()) {
            return std::nullopt;
        }
        return buf_[tail_];
    }

    bool empty() const { return size_ == 0; }
    bool full() const { return size_ == N; }
    std::size_t size() const { return size_; }
    static constexpr std::size_t capacity() { return N; }

private:
    std::array<T, N> buf_{};
    std::size_t head_ = 0;  // next write
    std::size_t tail_ = 0;  // next read
    std::size_t size_ = 0;
};

int main() {
    RingBuffer<char, 4> uart_rx;
    EMB_CHECK(uart_rx.empty());
    EMB_CHECK(!uart_rx.pop().has_value());

    for (char b : {'H', 'E', 'L', 'L'}) {
        EMB_CHECK(uart_rx.push(b));
    }
    EMB_CHECK(uart_rx.full());
    EMB_CHECK(!uart_rx.push('O'));             // dropped — caller decides what to do

    EMB_CHECK(uart_rx.peek() == 'H');
    EMB_CHECK(uart_rx.pop() == 'H');
    EMB_CHECK(uart_rx.push('O'));              // wraps around in memory
    std::printf("drained: ");
    while (auto b = uart_rx.pop()) {
        std::printf("%c", *b);
    }
    std::printf("\n");
    EMB_CHECK(uart_rx.empty());

    RingBuffer<int, 3> history;
    for (int i = 1; i <= 5; ++i) {
        history.push_overwrite(i);
    }
    EMB_CHECK(history.size() == 3);
    EMB_CHECK(history.pop() == 3);             // 1 and 2 were overwritten

    return emb::report("04_containers/_2_ring_buffer");
}
