/*
 * Exercise 06 - core (25 min) - Find the bug: the deferred driver object
 *
 * TASK
 *   Some objects can't be constructed when their owner is: a driver that
 *   needs the clocks configured, or a peripheral object whose parameters
 *   come from flash. Without the heap, the answer is storage inside the
 *   owner and placement new later. Deferred<T> (a minimal std::optional)
 *   does that:
 *
 *     struct Board {
 *         char rev;
 *         // DmaChannel is alignas(16)
 *         Deferred<DmaChannel> dma;
 *     };
 *     // construct now, in place
 *     board.dma.emplace(0x2000'0000u);
 *     board.dma->start();
 *     // end its life
 *     board.dma.reset();
 *
 *   It works in the bring-up test, which only ever emplaces once into a
 *   global. In the product, the DMA engine faults with an alignment error,
 *   and a driver that is re-initialised after a fault leaks its interrupt
 *   registration. There are THREE bugs in Deferred. Find and fix them.
 *
 * RULES
 *   No heap. Keep the interface of Deferred as it is.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   Done when every line says PASS.
 */
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <new>
#include <utility>

/* ===================== YOUR CODE ===================== */

// Storage for one T that is constructed later than its owner: a driver object
// whose constructor needs the clocks configured, created in place without the heap.
// The three bugs are in this class.
template <typename T>
class Deferred {
public:
    Deferred() noexcept = default;
    ~Deferred() = default;
    Deferred(const Deferred &) = delete;
    Deferred &operator=(const Deferred &) = delete;

    template <typename... Args>
    T &emplace(Args &&...args) {
        T *const p = ::new (static_cast<void *>(storage_)) T(std::forward<Args>(args)...);
        engaged_ = true;
        return *p;
    }

    void reset() noexcept { engaged_ = false; }

    bool has_value() const noexcept { return engaged_; }
    T *get() noexcept { return std::launder(reinterpret_cast<T *>(storage_)); }
    T &operator*() noexcept { return *get(); }
    T *operator->() noexcept { return get(); }

private:
    unsigned char storage_[sizeof(T)];
    bool engaged_ = false;
};

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static bool check(bool ok, int line) {
    if (!ok) {
        std::printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static bool check_eq(long long got, long long want, int line) {
    if (got != want) {
        std::printf("      line %d: got %lld, expected %lld\n", line, got, want);
        failures++;
        return false;
    }
    return true;
}

static void run(const char *name, void (*test)()) {
    const int before = failures;
    test();
    std::printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

// A driver object with a 16-byte alignment requirement (a DMA descriptor block).
struct alignas(16) DmaChannel {
    std::uint32_t desc[4];
    explicit DmaChannel(std::uint32_t base) : desc{base, base + 4, base + 8, base + 12} {}
};

// Counts lifetimes. Alignment 1, so the lifetime checks are meaningful even
// while the alignment bug is still there.
static int g_live, g_ctors, g_dtors;
struct Tracked {
    char id;
    explicit Tracked(char c) : id(c) {
        ++g_live;
        ++g_ctors;
    }
    ~Tracked() {
        --g_live;
        ++g_dtors;
    }
    Tracked(const Tracked &) = delete;
    Tracked &operator=(const Tracked &) = delete;
};

static void reset_counts() { g_live = g_ctors = g_dtors = 0; }

// The Deferred sits after a char, as it would inside a driver struct.
struct Board {
    char rev;
    Deferred<DmaChannel> dma;
};

static void test_storage_is_aligned_for_t() {
    // Checked before anything is constructed: placement new into misaligned
    // storage is undefined behaviour.
    if (!check(alignof(Deferred<DmaChannel>) >= alignof(DmaChannel), __LINE__)) {
        return;
    }
    Board b{};
    b.rev = 'C';
    DmaChannel &ch = b.dma.emplace(0x2000'0000u);
    check_eq(static_cast<long long>(reinterpret_cast<std::uintptr_t>(&ch) % alignof(DmaChannel)),
             0, __LINE__);
    check_eq(ch.desc[3], 0x2000'000C, __LINE__);
    check(b.dma.has_value(), __LINE__);
}

static void test_destructor_ends_the_lifetime() {
    reset_counts();
    {
        Deferred<Tracked> d;
        check(!d.has_value(), __LINE__);
        // Nothing is constructed until emplace.
        check_eq(g_ctors, 0, __LINE__);
        d.emplace('a');
        check_eq(d->id, 'a', __LINE__);
        check_eq(g_live, 1, __LINE__);
    }
    check_eq(g_live, 0, __LINE__);
    check_eq(g_dtors, 1, __LINE__);
}

static void test_emplace_twice_destroys_the_first() {
    reset_counts();
    {
        Deferred<Tracked> d;
        d.emplace('a');
        d.emplace('b');
        check_eq(g_live, 1, __LINE__);
        check_eq((*d).id, 'b', __LINE__);
    }
    check_eq(g_live, 0, __LINE__);
    check_eq(g_ctors, g_dtors, __LINE__);
}

static void test_reset_runs_the_destructor_once() {
    reset_counts();
    {
        Deferred<Tracked> d;
        d.emplace('a');
        d.reset();
        check(!d.has_value(), __LINE__);
        check_eq(g_live, 0, __LINE__);
        // Already empty: nothing to do.
        d.reset();
        check_eq(g_dtors, 1, __LINE__);
    }
    // Destroying an empty Deferred destroys nothing.
    check_eq(g_dtors, 1, __LINE__);
}

int main() {
    run("storage is aligned for T", test_storage_is_aligned_for_t);
    run("the destructor ends the lifetime", test_destructor_ends_the_lifetime);
    run("emplace twice destroys the first object", test_emplace_twice_destroys_the_first);
    run("reset runs the destructor once", test_reset_runs_the_destructor_once);
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What is alignof(unsigned char[16])? Where does storage_ end up inside
 *    Board?
 *
 * 2. Placement new starts a lifetime. What ends it? Count the destructor
 *    calls for emplace, emplace, reset and the end of the scope.
 *
 * 3. std::construct_at and std::destroy_at (C++20, <memory>) are the named
 *    forms of placement new and an explicit destructor call. std::launder is
 *    needed to reach an object created in storage through a pointer to the
 *    storage.
 *
 * FOLLOW-UP QUESTIONS
 *
 * - What does std::optional<T> give you on top of this (copy, move,
 *   value_or, constexpr)?
 * - Why does a moved-from or destroyed object still need its storage
 *   aligned?
 */
