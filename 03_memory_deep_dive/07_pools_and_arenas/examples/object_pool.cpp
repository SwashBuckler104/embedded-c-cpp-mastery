/*
 * object_pool.cpp - the C++ version of a fixed-block pool: storage for N
 * objects reserved statically, objects constructed in place with placement
 * new and destroyed explicitly, and an RAII handle that returns the slot to
 * the pool automatically (like std::unique_ptr with a custom deleter).
 * No heap, O(1) create/destroy, exhaustion is a predictable nullptr.
 */
#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>

#include "emb_test.h"

template <typename T, std::size_t N>
class ObjectPool {
public:
    ObjectPool() {
        for (std::size_t i = 0; i < N; ++i) {
            next_[i] = (i + 1 < N) ? static_cast<int>(i + 1) : -1; // thread the free list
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

TEST(create_destroy_reuse) {
    static ObjectPool<Message, 3> pool; // static: reserved in .bss at link time
    Message* a = pool.create(std::uint8_t{1}, std::uint16_t{10});
    Message* b = pool.create(std::uint8_t{2}, std::uint16_t{20});
    Message* c = pool.create(std::uint8_t{3}, std::uint16_t{30});
    CHECK(a && b && c);
    CHECK(pool.create(std::uint8_t{4}, std::uint16_t{40}) == nullptr); // exhausted
    CHECK_EQ(Message::live, 3);
    pool.destroy(b);
    CHECK_EQ_PTR(pool.create(std::uint8_t{5}, std::uint16_t{50}), b); // LIFO slot reuse
    pool.destroy(a);
    pool.destroy(b);
    pool.destroy(c);
    CHECK_EQ(Message::live, 0);
    {
        PoolPtr<Message, 3> m(pool, pool.create(std::uint8_t{9}, std::uint16_t{99}));
        CHECK(m && m->len == 99);
        CHECK_EQ(pool.in_use(), 1);
    }
    CHECK_EQ(pool.in_use(), 0); // returned automatically
}
