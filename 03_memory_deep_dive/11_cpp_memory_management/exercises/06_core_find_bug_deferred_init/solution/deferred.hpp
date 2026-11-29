#ifndef DEFERRED_HPP
#define DEFERRED_HPP
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

// Storage for one T that is constructed later than its owner: a driver object whose constructor
// needs the clocks configured, created in place without the heap.
template <typename T>
class Deferred {
public:
    Deferred() noexcept = default;
    // Bug 3 fixed: the owner's lifetime ends the T's lifetime.
    ~Deferred() { reset(); }
    Deferred(const Deferred&) = delete;
    Deferred& operator=(const Deferred&) = delete;

    template <typename... Args>
    T& emplace(Args&&... args) {
        reset();  // Bug 2 fixed: end the old object's lifetime before reusing its storage
        T* const p = std::construct_at(reinterpret_cast<T*>(storage_), std::forward<Args>(args)...);
        engaged_ = true;
        return *p;
    }

    // Bug 2 fixed: run the destructor, not only clear the flag.
    void reset() noexcept {
        if (engaged_) {
            std::destroy_at(get());
            engaged_ = false;
        }
    }

    bool has_value() const noexcept { return engaged_; }
    T* get() noexcept { return std::launder(reinterpret_cast<T*>(storage_)); }
    T& operator*() noexcept { return *get(); }
    T* operator->() noexcept { return get(); }

private:
    // Bug 1 fixed: raw byte storage has alignment 1 unless it's told otherwise.
    alignas(T) std::byte storage_[sizeof(T)];
    bool engaged_ = false;
};
#endif
