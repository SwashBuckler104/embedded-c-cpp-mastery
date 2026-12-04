/*
 * Exercise 06 - interview (30-40 min) - A typed object pool in C++ (placement new)
 *
 * Implement ObjectPool<T, N> below: storage for N objects of type T
 * inside the pool object itself (no heap), O(1) create and destroy, and correct object
 * lifetimes.
 *
 *     template <typename T, std::size_t N>
 *     class ObjectPool {
 *     public:
 *         template <typename... Args> T* create(Args&&... args);  // nullptr when full
 *         void destroy(T* obj);                                   // nullptr is a no-op
 *         std::size_t in_use() const;
 *         static constexpr std::size_t capacity() { return N; }
 *     };
 *
 * REQUIREMENTS
 *   - Storage is raw, suitably aligned bytes, for example alignas(T) std::byte bytes[sizeof(T)]
 *     per slot. Objects are constructed with placement new in create and destroyed with an
 *     explicit destructor call in destroy.
 *   - Over-aligned types must work (the checks use an alignas(32) type).
 *   - Builds with -fno-exceptions -fno-rtti.
 *   - Non-copyable.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>
#include <utility>

using namespace std;

/* ===================== YOUR CODE ===================== */

// TODO: implement storage, the free list, create (placement new) and destroy.
template <typename T, size_t N>
class ObjectPool {
public:
    ObjectPool() = default;
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <typename... Args>
    T* create(Args&&... args) {
        ((void)args, ...);
        return nullptr;
    }

    void destroy(T* obj) { (void)obj; }

    size_t in_use() const { return 0; }
    static constexpr size_t capacity() { return N; }
};

/* ============ CHECKS (no need to edit below) ============ */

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
        check_eq((uintmax_t)(reinterpret_cast<uintptr_t>(a) % 32u), 0u, __LINE__);
    }
}

int main(void) {
    run("constructs and destroys exactly", test_constructs_and_destroys_exactly);
    run("exhaustion and slot reuse", test_exhaustion_and_slot_reuse);
    run("over aligned type", test_over_aligned_type);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Keep a free list of slot indices (std::array<int, N> next_ plus int free_head_), threaded at
 *    construction.
 *
 * 2. ::new (static_cast<void*>(slot.bytes)) T(std::forward<Args>(args)...) constructs. obj->~T()
 *    destroys.
 *
 * 3. Recover the slot index from obj: compute the byte offset from &slots_[0] (through
 *    std::uintptr_t or std::byte*) and divide by sizeof(Slot).
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does the pool need alignas(T) on the slot, when an array of std::byte has alignment 1?
 *   - What happens if the user calls delete on a pool object? How would a PoolPtr RAII handle
 *     (see ../../examples/object_pool.cpp) prevent it?
 *   - When must you use std::launder? (When reusing storage whose old object had const or
 *     reference members, and you access the new object through the old pointer.)
 */
