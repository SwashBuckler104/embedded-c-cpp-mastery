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

using namespace std;

template <typename T, size_t N>
class ObjectPool {
public:
    ObjectPool() {
        for (size_t i = 0; i < N; ++i) {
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
        const auto i = static_cast<size_t>(free_head_);
        free_head_ = next_[i];
        ++in_use_;
        return ::new (static_cast<void*>(storage_[i].bytes)) T(forward<Args>(args)...);
    }

    void destroy(T* obj) {
        if (obj == nullptr) {
            return;
        }
        obj->~T();
        const auto i = static_cast<size_t>(reinterpret_cast<Slot*>(obj) - storage_.data());
        next_[i] = free_head_;
        free_head_ = static_cast<int>(i);
        --in_use_;
    }

    size_t in_use() const { return in_use_; }

private:
    struct alignas(T) Slot {
        byte bytes[sizeof(T)];
    };
    array<Slot, N> storage_{};
    array<int, N> next_{};
    int free_head_ = 0;
    size_t in_use_ = 0;
};

struct Message {
    static inline int live = 0;
    uint8_t type;
    uint16_t len;
    Message(uint8_t t, uint16_t l) : type(t), len(l) { ++live; }
    ~Message() { --live; }
};

// RAII handle: the slot goes back to the pool when the handle leaves scope.
template <typename T, size_t N>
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

    printf("--- 1. Three slots: the fourth create fails ---\n");
    Message *a = pool.create(uint8_t{1}, uint16_t{10});
    Message *b = pool.create(uint8_t{2}, uint16_t{20});
    Message *c = pool.create(uint8_t{3}, uint16_t{30});
    Message *d = pool.create(uint8_t{4}, uint16_t{40});
    printf("a, b, c created? %s\n", (a && b && c) ? "yes" : "no");
    printf("fourth create returned %s  (exhausted: predictable, no crash)\n",
           d == nullptr ? "nullptr" : "a pointer");
    printf("live messages: %d\n", Message::live);

    printf("\n--- 2. destroy() returns the slot; the next create reuses it ---\n");
    pool.destroy(b);
    Message *e = pool.create(uint8_t{5}, uint16_t{50});
    printf("new message in b's old slot? %s  (the free list is LIFO)\n",
           static_cast<void *>(e) == static_cast<void *>(b) ? "yes" : "no");
    pool.destroy(a);
    pool.destroy(e);
    pool.destroy(c);
    printf("live messages after destroying all: %d\n", Message::live);

    printf("\n--- 3. An RAII handle gives the slot back by itself ---\n");
    {
        PoolPtr<Message, 3> m(pool, pool.create(uint8_t{9}, uint16_t{99}));
        printf("inside the scope: m->len = %u, slots in use = %zu\n",
               static_cast<unsigned>(m->len), pool.in_use());
    }
    printf("after the scope:  slots in use = %zu  (the destructor returned it)\n",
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
