#ifndef DEFERRED_HPP
#define DEFERRED_HPP
#include <memory>
#include <new>
#include <utility>

// Storage for one T that is constructed later than its owner: a driver object whose constructor
// needs the clocks configured, created in place without the heap.
template <typename T>
class Deferred {
public:
    Deferred() noexcept = default;
    ~Deferred() = default;
    Deferred(const Deferred&) = delete;
    Deferred& operator=(const Deferred&) = delete;

    template <typename... Args>
    T& emplace(Args&&... args) {
        T* const p = ::new (static_cast<void*>(storage_)) T(std::forward<Args>(args)...);
        engaged_ = true;
        return *p;
    }

    void reset() noexcept { engaged_ = false; }

    bool has_value() const noexcept { return engaged_; }
    T* get() noexcept { return std::launder(reinterpret_cast<T*>(storage_)); }
    T& operator*() noexcept { return *get(); }
    T* operator->() noexcept { return get(); }

private:
    unsigned char storage_[sizeof(T)];
    bool engaged_ = false;
};
#endif
