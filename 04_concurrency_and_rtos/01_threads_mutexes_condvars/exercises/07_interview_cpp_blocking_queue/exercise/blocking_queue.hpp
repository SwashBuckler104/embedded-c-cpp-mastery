#pragma once
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <utility>

// TODO: implement a bounded blocking queue.
template <typename T, std::size_t Capacity>
class BlockingQueue {
public:
    bool push(T value) {
        (void)value;
        return false;
    }
    std::optional<T> pop() { return std::nullopt; }
    template <class Rep, class Period>
    std::optional<T> pop_for(std::chrono::duration<Rep, Period> timeout) {
        (void)timeout;
        return std::nullopt;
    }
    void close() {}
    std::size_t size() const { return 0; }
};
