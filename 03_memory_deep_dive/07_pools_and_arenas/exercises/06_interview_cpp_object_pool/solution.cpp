/*
 * Solution 06 - A typed object pool in C++ (placement new, explicit destruction)
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
 */

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>
#include <utility>

/* ===================== SOLUTION ===================== */

template <typename T, std::size_t N>
class ObjectPool {
    static_assert(N > 0, "pool needs at least one slot");

public:
    ObjectPool() {
        for (std::size_t i = 0; i < N; ++i) {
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
        // Begin the object's lifetime in raw, correctly aligned storage.
        return ::new (static_cast<void*>(slots_[i].bytes)) T(std::forward<Args>(args)...);
    }

    void destroy(T* obj) {
        if (obj == nullptr) {
            return;
        }
        obj->~T(); // end the lifetime; the bytes stay
        const auto offset = reinterpret_cast<std::uintptr_t>(obj) -
                            reinterpret_cast<std::uintptr_t>(slots_.data());
        const std::size_t i = offset / sizeof(Slot);
        next_[i] = free_head_;
        free_head_ = static_cast<int>(i);
        --in_use_;
    }

    std::size_t in_use() const { return in_use_; }
    static constexpr std::size_t capacity() { return N; }

private:
    struct alignas(T) Slot {
        std::byte bytes[sizeof(T)];
    };
    std::array<Slot, N> slots_{};
    std::array<int, N> next_{};
    int free_head_ = 0;
    std::size_t in_use_ = 0;
};

/* ============ CHECKS (same as exercise.cpp) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

struct Tracked {
    static inline int constructed = 0;
    static inline int destroyed = 0;
    int id;
    explicit Tracked(int i) : id(i) { ++constructed; }
    ~Tracked() { ++destroyed; }
};

struct alignas(32) Aligned {
    float v[8];
};

static void test_constructs_and_destroys_exactly(void) {
    static ObjectPool<Tracked, 4> pool;
    Tracked* a = pool.create(1);
    Tracked* b = pool.create(2);
    if (!check(a != nullptr && b != nullptr, __LINE__)) return;
    check_eq((uintmax_t)a->id, 1, __LINE__);
    check_eq((uintmax_t)(Tracked::constructed), 2, __LINE__);
    pool.destroy(a);
    check_eq((uintmax_t)(Tracked::destroyed), 1, __LINE__);
    check_eq((uintmax_t)pool.in_use(), 1, __LINE__);
    pool.destroy(nullptr);
    pool.destroy(b);
    check_eq((uintmax_t)(Tracked::destroyed), 2, __LINE__);
}

static void test_exhaustion_and_slot_reuse(void) {
    static ObjectPool<Tracked, 3> pool;
    Tracked* p[3];
    for (int i = 0; i < 3; ++i) {
        p[i] = pool.create(i);
        if (!check(p[i] != nullptr, __LINE__)) return;
    }
    check(pool.create(99) == nullptr, __LINE__);
    pool.destroy(p[1]);
    Tracked* again = pool.create(7);
    check_ptr(again, p[1], __LINE__);
    check_eq((uintmax_t)again->id, 7, __LINE__);
    pool.destroy(p[0]);
    pool.destroy(again);
    pool.destroy(p[2]);
    check_eq((uintmax_t)pool.in_use(), 0, __LINE__);
}

static void test_over_aligned_type(void) {
    static ObjectPool<Aligned, 5> pool;
    for (int i = 0; i < 5; ++i) {
        Aligned* a = pool.create();
        if (!check(a != nullptr, __LINE__)) return;
        check_eq((uintmax_t)(reinterpret_cast<std::uintptr_t>(a) % 32u), 0u, __LINE__);
    }
}

int main(void) {
    run("constructs and destroys exactly", test_constructs_and_destroys_exactly);
    run("exhaustion and slot reuse", test_exhaustion_and_slot_reuse);
    run("over aligned type", test_over_aligned_type);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
