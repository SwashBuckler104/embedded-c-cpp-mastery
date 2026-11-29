#ifndef STATIC_VECTOR_HPP
#define STATIC_VECTOR_HPP
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

// A vector with a fixed capacity N and its storage inline: no heap, and no T constructed until
// it's added.
//
//   storage_: [ T0 | T1 | T2 | ....raw bytes.... ]     alignas(T), N * sizeof(T)
//              <-- size_ live objects -->
//
// Invariant: exactly the first size_ slots hold objects whose lifetime has begun.
template <typename T, std::size_t N>
class StaticVector {
    static_assert(N > 0, "capacity must be positive");

public:
    StaticVector() noexcept = default;
    ~StaticVector() { clear(); }
    StaticVector(const StaticVector&) = delete;
    StaticVector& operator=(const StaticVector&) = delete;

    template <typename... Args>
    T* emplace_back(Args&&... args) {
        if (full()) {
            return nullptr;
        }
        T* const p = std::construct_at(raw(size_), std::forward<Args>(args)...);
        ++size_;  // only after construction succeeded
        return p;
    }
    bool push_back(const T& v) { return emplace_back(v) != nullptr; }

    void pop_back() noexcept {
        --size_;
        std::destroy_at(slot(size_));
    }
    // Destroy in reverse order of construction, as arrays and std::vector do.
    void clear() noexcept {
        while (size_ > 0) {
            pop_back();
        }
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
    // Address of slot i before an object lives there (for construction).
    T* raw(std::size_t i) noexcept { return reinterpret_cast<T*>(storage_ + i * sizeof(T)); }
    // Pointer to the live object in slot i: launder, because the object was created in the
    // storage and the pointer is derived from the storage, not from construct_at's result.
    T* slot(std::size_t i) noexcept { return std::launder(raw(i)); }
    const T* slot(std::size_t i) const noexcept {
        return std::launder(reinterpret_cast<const T*>(storage_ + i * sizeof(T)));
    }

    alignas(T) std::byte storage_[N * sizeof(T)];
    std::size_t size_ = 0;
};
#endif
