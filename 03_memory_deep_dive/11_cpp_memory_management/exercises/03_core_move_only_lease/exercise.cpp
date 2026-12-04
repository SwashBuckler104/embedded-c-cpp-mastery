/*
 * Exercise 03 - core (30 min) - A move-only buffer lease (the rule of five)
 *
 * DMA buffers come from a small pool. A DmaLease owns one buffer and gives it back when it's
 * destroyed. It must be impossible to copy (two owners would give the buffer back twice) but
 * possible to move (to hand the buffer to a driver, or return it from a function).
 *
 *     class DmaLease {
 *     public:
 *         DmaLease() noexcept = default;           // empty: owns nothing
 *         explicit DmaLease(int slot) noexcept;    // takes ownership of a pool slot
 *         ~DmaLease();                             // gives the slot back, if any
 *         DmaLease(DmaLease&& other) noexcept;     // steals; other becomes empty
 *         // gives back its own slot first; self-move is a no-op
 *         DmaLease& operator=(DmaLease&& other) noexcept;
 *         DmaLease(const DmaLease&) = delete;
 *         DmaLease& operator=(const DmaLease&) = delete;
 *
 *         bool valid() const noexcept;
 *         std::uint8_t* data() const noexcept;     // nullptr when empty
 *         // give up ownership WITHOUT returning: the slot, or -1
 *         int release() noexcept;
 *     private:
 *         int slot_ = -1;
 *     };
 *
 *     DmaLease dma_acquire();                      // an empty lease if the pool is exhausted
 *
 *     // provided by the pool (the checks)
 *     int pool_take();                             // a free slot, or -1
 *     void pool_give(int slot);
 *     std::uint8_t* pool_buffer(int slot);
 *
 * The class definition is above; implement the members in exercise.cpp. The checks' pool
 * counts double returns and leaks.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <cstdint>
#include <cstdio>
#include <type_traits>
#include <utility>

class DmaLease {
public:
    DmaLease() noexcept = default;
    explicit DmaLease(int slot) noexcept;
    ~DmaLease();
    DmaLease(DmaLease&& other) noexcept;
    DmaLease& operator=(DmaLease&& other) noexcept;
    DmaLease(const DmaLease&) = delete;
    DmaLease& operator=(const DmaLease&) = delete;

    bool valid() const noexcept;
    std::uint8_t* data() const noexcept;
    int release() noexcept;

private:
    int slot_ = -1;
};

int pool_take();
void pool_give(int slot);
std::uint8_t* pool_buffer(int slot);

/* ===================== YOUR CODE ===================== */

DmaLease::DmaLease(int slot) noexcept : slot_(slot) {}

DmaLease::~DmaLease() {
    if (slot_ >= 0) {
        pool_give(slot_);
    }
}

// TODO: the moved-from object still thinks it owns the slot
DmaLease::DmaLease(DmaLease&& other) noexcept : slot_(other.slot_) {}

// TODO: leaks the current slot, and leaves other owning too
DmaLease& DmaLease::operator=(DmaLease&& other) noexcept {
    slot_ = other.slot_;
    return *this;
}

bool DmaLease::valid() const noexcept { return slot_ >= 0; }

std::uint8_t* DmaLease::data() const noexcept { return pool_buffer(slot_); }

int DmaLease::release() noexcept {
    // TODO
    return slot_;
}

DmaLease dma_acquire() { return DmaLease(pool_take()); }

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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static_assert(!std::is_copy_constructible_v<DmaLease>);
static_assert(!std::is_copy_assignable_v<DmaLease>);
static_assert(std::is_nothrow_move_constructible_v<DmaLease>);
static_assert(std::is_nothrow_move_assignable_v<DmaLease>);

// ---- the pool: 3 buffers, with double-return detection ----
static std::uint8_t g_buf[3][64];
static bool g_taken[3];
static int g_double_returns;

int pool_take() {
    for (int i = 0; i < 3; ++i) {
        if (!g_taken[i]) {
            g_taken[i] = true;
            return i;
        }
    }
    return -1;
}
void pool_give(int slot) {
    if (slot < 0 || slot >= 3 || !g_taken[slot]) {
        ++g_double_returns;
        return;
    }
    g_taken[slot] = false;
}
std::uint8_t* pool_buffer(int slot) { return (slot >= 0 && slot < 3) ? g_buf[slot] : nullptr; }

static int taken() { return int(g_taken[0]) + int(g_taken[1]) + int(g_taken[2]); }
static void reset_pool() {
    g_taken[0] = g_taken[1] = g_taken[2] = false;
    g_double_returns = 0;
}

static void test_acquire_and_scope_release(void) {
    reset_pool();
    {
        DmaLease a = dma_acquire();
        if (!check(a.valid(), __LINE__)) return;
        check(a.data() == g_buf[0], __LINE__);
        check_eq((uintmax_t)taken(), 1, __LINE__);
    }
    check_eq((uintmax_t)taken(), 0, __LINE__);
    check_eq((uintmax_t)g_double_returns, 0, __LINE__);
}

static void test_move_construction_transfers(void) {
    reset_pool();
    {
        DmaLease a = dma_acquire();
        DmaLease b(std::move(a));
        check(!a.valid(), __LINE__);
        check(a.data() == nullptr, __LINE__);
        check(b.valid(), __LINE__);
    }
    check_eq((uintmax_t)taken(), 0, __LINE__);
    check_eq((uintmax_t)g_double_returns, 0, __LINE__);
}

static void test_move_assignment_returns_the_old_buffer(void) {
    reset_pool();
    {
        DmaLease a = dma_acquire(); // slot 0
        DmaLease b = dma_acquire(); // slot 1
        b = std::move(a);           // slot 1 goes back now
        check_eq((uintmax_t)taken(), 1, __LINE__);
        check(b.data() == g_buf[0], __LINE__);
        DmaLease& self = b;
        b = std::move(self); // self-move: nothing happens
        check(b.valid(), __LINE__);
        check_eq((uintmax_t)taken(), 1, __LINE__);
    }
    check_eq((uintmax_t)taken(), 0, __LINE__);
    check_eq((uintmax_t)g_double_returns, 0, __LINE__);
}

static void test_exhaustion_and_release(void) {
    reset_pool();
    DmaLease a = dma_acquire(), b = dma_acquire(), c = dma_acquire();
    DmaLease d = dma_acquire();
    check(!d.valid(), __LINE__);
    const int raw = c.release(); // handed to a C driver, which will give it back itself
    check_eq((uintmax_t)raw, 2, __LINE__);
    check(!c.valid(), __LINE__);
    check_eq((uintmax_t)taken(), 3, __LINE__);
    pool_give(raw);
    check_eq((uintmax_t)taken(), 2, __LINE__);
    check_eq((uintmax_t)g_double_returns, 0, __LINE__);
}

int main(void) {
    run("acquire and scope release", test_acquire_and_scope_release);
    run("move construction transfers", test_move_construction_transfers);
    run("move assignment returns the old buffer", test_move_assignment_returns_the_old_buffer);
    run("exhaustion and release", test_exhaustion_and_release);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The move constructor copies other.slot_ and sets it to -1. The move assignment gives back its
 *    own slot (if any), then does the same, but only if this != &other.
 *
 * 2. release() is for handing ownership to code that isn't RAII-aware (a C driver that returns the
 *    buffer itself in its completion callback). std::unique_ptr::release has the same meaning.
 */
