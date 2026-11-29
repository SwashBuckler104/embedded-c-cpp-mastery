#ifndef STATIC_VECTOR_HPP
#define STATIC_VECTOR_HPP
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

// A vector with a fixed capacity N and its storage inline: no heap, and no T constructed until
// it's added.
template <typename T, std::size_t N>
class StaticVector {
    static_assert(N > 0, "capacity must be positive");

public:
    StaticVector() noexcept = default;
    ~StaticVector() {
        // TODO
    }
    StaticVector(const StaticVector&) = delete;
    StaticVector& operator=(const StaticVector&) = delete;

    // Constructs a T in the next slot; nullptr (and nothing constructed) when full.
    template <typename... Args>
    T* emplace_back(Args&&... args) {
        // TODO
        ((void)args, ...);
        return nullptr;
    }
    bool push_back(const T& v) { return emplace_back(v) != nullptr; }

    void pop_back() noexcept {
        // TODO: precondition !empty()
    }
    void clear() noexcept {
        // TODO
    }

    std::size_t size() const noexcept { return size_; }
    static constexpr std::size_t capacity() noexcept { return N; }
    bool empty() const noexcept { return size_ == 0; }
    bool full() const noexcept { return size_ == N; }

    T& operator[](std::size_t i) noexcept { return *slot(i); }
    const T& operator[](std::size_t i) const noexcept { return *slot(i); }
    T* begin() noexcept { return slot(0); }
    T* end() noexcept { return slot(0) + size_; }

private:
    T* slot(std::size_t i) noexcept {
        // TODO: the address of element i, as a T*
        (void)i;
        return nullptr;
    }
    const T* slot(std::size_t i) const noexcept {
        (void)i;
        return nullptr;
    }

    unsigned char storage_[N * sizeof(T)];  // TODO: is this storage usable for a T?
    std::size_t size_ = 0;
};
#endif
