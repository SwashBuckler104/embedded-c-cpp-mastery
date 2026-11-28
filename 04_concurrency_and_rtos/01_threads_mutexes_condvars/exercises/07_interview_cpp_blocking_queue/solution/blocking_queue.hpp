#pragma once
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <utility>

template <typename T, std::size_t Capacity>
class BlockingQueue {
    static_assert(Capacity > 0, "capacity must be positive");

public:
    bool push(T value) {
        std::unique_lock<std::mutex> lock(mutex_);
        not_full_.wait(lock, [&] { return count_ < Capacity || closed_; });
        if (closed_) {
            return false;
        }
        slots_[(head_ + count_) % Capacity] = std::move(value);
        ++count_;
        lock.unlock();
        not_empty_.notify_one();
        return true;
    }

    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        not_empty_.wait(lock, [&] { return count_ > 0 || closed_; });
        return take(lock);
    }

    template <class Rep, class Period>
    std::optional<T> pop_for(std::chrono::duration<Rep, Period> timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!not_empty_.wait_for(lock, timeout, [&] { return count_ > 0 || closed_; })) {
            return std::nullopt; // timed out
        }
        return take(lock);
    }

    void close() {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

    std::size_t size() const {
        const std::lock_guard<std::mutex> lock(mutex_);
        return count_;
    }

private:
    std::optional<T> take(std::unique_lock<std::mutex>& lock) {
        if (count_ == 0) {
            return std::nullopt; // closed and drained
        }
        std::optional<T> v = std::move(slots_[head_]);
        slots_[head_].reset();
        head_ = (head_ + 1) % Capacity;
        --count_;
        lock.unlock();
        not_full_.notify_one();
        return v;
    }

    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
    std::array<std::optional<T>, Capacity> slots_{};
    std::size_t head_ = 0;
    std::size_t count_ = 0;
    bool closed_ = false;
};
