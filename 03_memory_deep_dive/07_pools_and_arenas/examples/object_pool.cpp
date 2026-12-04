/*
 * object_pool.cpp - a fixed-block object pool in C++: placement new, no heap
 *
 * Storage for N objects is reserved statically. create() constructs an
 * object in a free slot with placement new; destroy() runs its destructor and
 * puts the slot back on a free list. An RAII handle returns the slot
 * automatically (like std::unique_ptr with a custom deleter).
 * No heap, O(1) create and destroy, and running out is a predictable nullptr.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g object_pool.cpp -o object_pool && ./object_pool
 */
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>
#include <utility>

template <typename T, std::size_t N>
class ObjectPool {
public:
    ObjectPool() {
        for (std::size_t i = 0; i < N; ++i) {
            // thread the free list through the slots: 0 -> 1 -> ... -> -1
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
        return ::new (static_cast<void*>(storage_[i].bytes)) T(std::forward<Args>(args)...);
    }

    void destroy(T* obj) {
        if (obj == nullptr) {
            return;
        }
        obj->~T();
        const auto i = static_cast<std::size_t>(reinterpret_cast<Slot*>(obj) - storage_.data());
        next_[i] = free_head_;
        free_head_ = static_cast<int>(i);
        --in_use_;
    }

    std::size_t in_use() const { return in_use_; }

private:
    struct alignas(T) Slot {
        std::byte bytes[sizeof(T)];
    };
    std::array<Slot, N> storage_{};
    std::array<int, N> next_{};
    int free_head_ = 0;
    std::size_t in_use_ = 0;
};

struct Message {
    static inline int live = 0;
    std::uint8_t type;
    std::uint16_t len;
    Message(std::uint8_t t, std::uint16_t l) : type(t), len(l) { ++live; }
    ~Message() { --live; }
};

// RAII handle: the slot goes back to the pool when the handle leaves scope.
template <typename T, std::size_t N>
class PoolPtr {
public:
    PoolPtr(ObjectPool<T, N>& pool, T* p) : pool_(pool), p_(p) {}
    ~PoolPtr() { pool_.destroy(p_); }
    PoolPtr(const PoolPtr&) = delete;
    PoolPtr& operator=(const PoolPtr&) = delete;
    T* operator->() const { return p_; }
    explicit operator bool() const { return p_ != nullptr; }

private:
    ObjectPool<T, N>& pool_;
    T* p_;
};

int main() {
    // static: reserved in .bss at link time, no heap
    static ObjectPool<Message, 3> pool;

    std::printf("--- 1. Three slots: the fourth create fails ---\n");
    Message *a = pool.create(std::uint8_t{1}, std::uint16_t{10});
    Message *b = pool.create(std::uint8_t{2}, std::uint16_t{20});
    Message *c = pool.create(std::uint8_t{3}, std::uint16_t{30});
    Message *d = pool.create(std::uint8_t{4}, std::uint16_t{40});
    std::printf("a, b, c created? %s\n", (a && b && c) ? "yes" : "no");
    std::printf("fourth create returned %s  (exhausted: predictable, no crash)\n",
                d == nullptr ? "nullptr" : "a pointer");
    std::printf("live messages: %d\n", Message::live);

    std::printf("\n--- 2. destroy() returns the slot; the next create reuses it ---\n");
    pool.destroy(b);
    Message *e = pool.create(std::uint8_t{5}, std::uint16_t{50});
    std::printf("new message in b's old slot? %s  (the free list is LIFO)\n",
                static_cast<void *>(e) == static_cast<void *>(b) ? "yes" : "no");
    pool.destroy(a);
    pool.destroy(e);
    pool.destroy(c);
    std::printf("live messages after destroying all: %d\n", Message::live);

    std::printf("\n--- 3. An RAII handle gives the slot back by itself ---\n");
    {
        PoolPtr<Message, 3> m(pool, pool.create(std::uint8_t{9}, std::uint16_t{99}));
        std::printf("inside the scope: m->len = %u, slots in use = %zu\n",
                    static_cast<unsigned>(m->len), pool.in_use());
    }
    std::printf("after the scope:  slots in use = %zu  (the destructor returned it)\n",
                pool.in_use());
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Three slots: the fourth create fails ---
 *   a, b, c created? yes
 *   fourth create returned nullptr  (exhausted: predictable, no crash)
 *   live messages: 3
 *
 *   --- 2. destroy() returns the slot; the next create reuses it ---
 *   new message in b's old slot? yes  (the free list is LIFO)
 *   live messages after destroying all: 0
 *
 *   --- 3. An RAII handle gives the slot back by itself ---
 *   inside the scope: m->len = 99, slots in use = 1
 *   after the scope:  slots in use = 0  (the destructor returned it)
 */
