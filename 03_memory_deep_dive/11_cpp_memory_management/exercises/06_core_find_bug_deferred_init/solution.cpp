/*
 * Solution 06 - Find the bug: the deferred driver object
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
 *
 * THE BUGS
 *   1. unsigned char storage_[sizeof(T)] has alignment 1. Inside Board it
 *      lands at offset 1, so a 16-byte aligned DmaChannel is built at a
 *      misaligned address. Fix: alignas(T) on the storage.
 *   2. reset() only clears the flag; the destructor never runs. emplace()
 *      on an engaged Deferred builds a new object over the old one without
 *      ending its lifetime (the leaked interrupt registration). Fix:
 *      reset() calls std::destroy_at, and emplace() calls reset() first.
 *   3. The defaulted destructor ignores the T inside. Fix: ~Deferred()
 *      calls reset().
 *
 *   std::construct_at and std::destroy_at (C++20, <memory>) are the named
 *   forms of placement new and an explicit destructor call. std::launder is
 *   needed to reach an object created in storage through a pointer to the
 *   storage.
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
template <typename T>
class Deferred {
public:
    Deferred() noexcept = default;
    // Bug 3 fixed: the owner's lifetime ends the T's lifetime.
    ~Deferred() { reset(); }
    Deferred(const Deferred &) = delete;
    Deferred &operator=(const Deferred &) = delete;

    template <typename... Args>
    T &emplace(Args &&...args) {
        // Bug 2 fixed: end the old object's lifetime before reusing its storage.
        reset();
        T *const p =
            std::construct_at(reinterpret_cast<T *>(storage_), std::forward<Args>(args)...);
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
    T *get() noexcept { return std::launder(reinterpret_cast<T *>(storage_)); }
    T &operator*() noexcept { return *get(); }
    T *operator->() noexcept { return get(); }

private:
    // Bug 1 fixed: raw byte storage has alignment 1 unless it's told otherwise.
    alignas(T) std::byte storage_[sizeof(T)];
    bool engaged_ = false;
};

/* ============ CHECKS (same as exercise.cpp) ============ */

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
