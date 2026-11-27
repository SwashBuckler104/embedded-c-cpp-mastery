// 10_memory_and_toolchain / _2_static_object_pool
// Java: `new Message()` and let GC clean up.
// Firmware: dynamic allocation is risky (fragmentation, non-deterministic
// time, out-of-memory at 3 a.m. in the field). The usual compromise is a
// fixed-block POOL: N slots of the same size, reserved at link time.
// Allocation and free are O(1), there's no fragmentation, and "out of memory"
// becomes a predictable, testable condition.

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>
#include <utility>

#include "emb/check.hpp"

template <typename T, std::size_t N>
class ObjectPool {
public:
    ObjectPool() {
        // Thread every slot onto the free list.
        for (std::size_t i = 0; i < N; ++i) {
            next_[i] = (i + 1 < N) ? static_cast<int>(i + 1) : -1;
        }
    }

    template <typename... Args>
    T* create(Args&&... args) {
        // >>> SOLUTION: pop free_head_; return nullptr if -1; placement-new T in that slot
        if (free_head_ < 0) {
            return nullptr;
        }
        const auto i = static_cast<std::size_t>(free_head_);
        free_head_ = next_[i];
        ++in_use_;
        return ::new (static_cast<void*>(&storage_[i])) T(std::forward<Args>(args)...);
        // <<< SOLUTION
    }

    void destroy(T* obj) {
        if (obj == nullptr) {
            return;
        }
        obj->~T();
        const auto i = static_cast<std::size_t>(reinterpret_cast<Slot*>(obj) - storage_.data());
        // >>> SOLUTION: push slot i back onto the free list
        next_[i] = free_head_;
        free_head_ = static_cast<int>(i);
        --in_use_;
        // <<< SOLUTION
    }

    std::size_t in_use() const { return in_use_; }
    static constexpr std::size_t capacity() { return N; }

private:
    struct alignas(T) Slot {
        std::byte bytes[sizeof(T)];
    };
    std::array<Slot, N> storage_{};
    std::array<int, N> next_{};
    int free_head_ = 0;
    std::size_t in_use_ = 0;
};

// A message object as you'd pass between tasks in an RTOS.
struct Message {
    static inline int live = 0;
    uint8_t type;
    uint16_t len;
    Message(uint8_t t, uint16_t l) : type(t), len(l) { ++live; }
    ~Message() { --live; }
};

// RAII handle so messages return to the pool automatically (like unique_ptr).
template <typename T, std::size_t N>
class PoolPtr {
public:
    PoolPtr(ObjectPool<T, N>& pool, T* p) : pool_(pool), p_(p) {}
    ~PoolPtr() { pool_.destroy(p_); }
    PoolPtr(const PoolPtr&) = delete;
    PoolPtr& operator=(const PoolPtr&) = delete;
    T* operator->() { return p_; }
    explicit operator bool() const { return p_ != nullptr; }

private:
    ObjectPool<T, N>& pool_;
    T* p_;
};

int main() {
    static ObjectPool<Message, 3> pool;   // static => reserved in .bss, size known at link time

    Message* a = pool.create(uint8_t{1}, uint16_t{10});
    Message* b = pool.create(uint8_t{2}, uint16_t{20});
    Message* c = pool.create(uint8_t{3}, uint16_t{30});
    EMB_CHECK(a && b && c);
    EMB_CHECK(pool.create(uint8_t{4}, uint16_t{40}) == nullptr);   // exhausted — predictable!
    EMB_CHECK(Message::live == 3);

    pool.destroy(b);
    EMB_CHECK(pool.in_use() == 2);
    Message* d = pool.create(uint8_t{5}, uint16_t{50});
    EMB_CHECK(d == b);                          // reused the freed slot

    pool.destroy(a);
    pool.destroy(c);
    pool.destroy(d);
    EMB_CHECK(pool.in_use() == 0 && Message::live == 0);

    {
        PoolPtr<Message, 3> msg(pool, pool.create(uint8_t{9}, uint16_t{99}));
        EMB_CHECK(msg && msg->len == 99);
        EMB_CHECK(pool.in_use() == 1);
    }
    EMB_CHECK(pool.in_use() == 0);              // returned automatically

    std::printf("pool of 3 Messages occupies %zu bytes, fixed at link time\n", sizeof(pool));
    return emb::report("10_memory_and_toolchain/_2_static_object_pool");
}
