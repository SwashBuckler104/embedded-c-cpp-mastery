#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>

// TODO: implement storage, the free list, create (placement new) and destroy.
template <typename T, std::size_t N>
class ObjectPool {
public:
    ObjectPool() = default;
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <typename... Args>
    T* create(Args&&... args) {
        ((void)args, ...);
        return nullptr;
    }

    void destroy(T* obj) { (void)obj; }

    std::size_t in_use() const { return 0; }
    static constexpr std::size_t capacity() { return N; }
};
