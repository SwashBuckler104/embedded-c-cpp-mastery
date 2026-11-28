#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>

template <typename T, std::size_t N>
class ObjectPool {
    static_assert(N > 0, "pool needs at least one slot");

public:
    ObjectPool() {
        for (std::size_t i = 0; i < N; ++i) {
            next_[i] = (i + 1 < N) ? static_cast<int>(i + 1) : -1;
        }
    }
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <typename... Args>
    T* create(Args&&... args) {
        if (free_head_ < 0) {
            return nullptr;
        }
        const auto i = static_cast<std::size_t>(free_head_);
        free_head_ = next_[i];
        ++in_use_;
        // Begin the object's lifetime in raw, correctly aligned storage.
        return ::new (static_cast<void*>(slots_[i].bytes)) T(std::forward<Args>(args)...);
    }

    void destroy(T* obj) {
        if (obj == nullptr) {
            return;
        }
        obj->~T(); // end the lifetime; the bytes stay
        const auto offset = reinterpret_cast<std::uintptr_t>(obj) -
                            reinterpret_cast<std::uintptr_t>(slots_.data());
        const std::size_t i = offset / sizeof(Slot);
        next_[i] = free_head_;
        free_head_ = static_cast<int>(i);
        --in_use_;
    }

    std::size_t in_use() const { return in_use_; }
    static constexpr std::size_t capacity() { return N; }

private:
    struct alignas(T) Slot {
        std::byte bytes[sizeof(T)];
    };
    std::array<Slot, N> slots_{};
    std::array<int, N> next_{};
    int free_head_ = 0;
    std::size_t in_use_ = 0;
};
