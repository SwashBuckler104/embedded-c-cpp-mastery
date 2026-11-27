// 04_containers / _3_static_vector
// Java equivalent: list/ListTestCrud.java (ArrayList add/get/set/remove)
//
// A StaticVector has an ArrayList-like API but a compile-time max capacity,
// so its storage is inline (no heap). Libraries like ETL (etl::vector) and
// Boost.Container (static_vector) provide production versions; C++26 adds
// std::inplace_vector. Writing one yourself teaches placement new and
// object lifetime — so here it is.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>
#include <utility>

#include "emb/check.hpp"

template <typename T, std::size_t N>
class StaticVector {
public:
    StaticVector() = default;
    ~StaticVector() { clear(); }
    StaticVector(const StaticVector&) = delete;
    StaticVector& operator=(const StaticVector&) = delete;

    // Java list.add(x) — returns false instead of growing.
    bool push_back(const T& value) {
        // >>> SOLUTION: if full return false; else placement-new into slot size_
        if (size_ == N) {
            return false;
        }
        ::new (static_cast<void*>(slot(size_))) T(value);
        ++size_;
        return true;
        // <<< SOLUTION
    }

    template <typename... Args>
    bool emplace_back(Args&&... args) {
        if (size_ == N) {
            return false;
        }
        ::new (static_cast<void*>(slot(size_))) T(std::forward<Args>(args)...);
        ++size_;
        return true;
    }

    void pop_back() {
        if (size_ > 0) {
            --size_;
            std::launder(slot(size_))->~T();
        }
    }

    // Java list.remove(index) — shifts the tail left, preserves order. O(n)
    void erase(std::size_t index) {
        // >>> SOLUTION: move elements [index+1, size) one left, then pop_back
        if (index >= size_) {
            return;
        }
        for (std::size_t i = index; i + 1 < size_; ++i) {
            (*this)[i] = std::move((*this)[i + 1]);
        }
        pop_back();
        // <<< SOLUTION
    }

    // Faster removal when order doesn't matter: swap with last. O(1)
    void erase_unordered(std::size_t index) {
        if (index >= size_) {
            return;
        }
        if (index != size_ - 1) {
            (*this)[index] = std::move((*this)[size_ - 1]);
        }
        pop_back();
    }

    void clear() {
        while (size_ > 0) {
            pop_back();
        }
    }

    T& operator[](std::size_t i) { return *std::launder(slot(i)); }
    const T& operator[](std::size_t i) const { return *std::launder(slot(i)); }

    T* begin() { return std::launder(slot(0)); }
    T* end() { return begin() + size_; }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    static constexpr std::size_t capacity() { return N; }

private:
    T* slot(std::size_t i) { return reinterpret_cast<T*>(storage_) + i; }
    const T* slot(std::size_t i) const { return reinterpret_cast<const T*>(storage_) + i; }

    alignas(T) std::byte storage_[sizeof(T) * N];  // raw, uninitialised memory
    std::size_t size_ = 0;
};

struct Task {
    uint8_t id;
    uint8_t priority;
};

int main() {
    StaticVector<Task, 4> tasks;
    EMB_CHECK(tasks.push_back(Task{1, 3}));
    EMB_CHECK(tasks.emplace_back(Task{2, 1}));
    EMB_CHECK(tasks.push_back(Task{3, 2}));
    EMB_CHECK(tasks.push_back(Task{4, 5}));
    EMB_CHECK(!tasks.push_back(Task{5, 0}));    // capacity reached

    tasks[0].priority = 9;                       // Java list.set
    EMB_CHECK(tasks[0].priority == 9);

    tasks.erase(1);                              // remove id=2, keep order
    EMB_CHECK(tasks.size() == 3);
    EMB_CHECK(tasks[1].id == 3 && tasks[2].id == 4);

    tasks.erase_unordered(0);                    // id=4 moves into slot 0
    EMB_CHECK(tasks[0].id == 4);

    std::printf("tasks: ");
    for (const Task& t : tasks) {
        std::printf("{id=%u,prio=%u} ", t.id, t.priority);
    }
    std::printf("\nsizeof(StaticVector<Task,4>)=%zu (all inline)\n", sizeof(tasks));

    return emb::report("04_containers/_3_static_vector");
}
