/*
 * Exercise 04 - core (25-30 min) - A generic SPSC queue in C++
 *
 * Write exercise 03 as a reusable C++ template in exercise/spsc_queue.hpp. The element type and
 * capacity are template parameters, the storage is inline, and the capacity is checked at
 * compile time.
 *
 *     template <typename T, std::size_t N>   // N: power of two, checked with static_assert
 *     class SpscQueue {
 *     public:
 *         bool try_push(const T& v);              // producer only
 *         std::optional<T> try_pop();             // consumer only
 *         std::size_t size_approx() const;        // either side; may be stale
 *         static constexpr std::size_t capacity() { return N; }
 *     };
 *
 * RULES
 *   - std::atomic<std::size_t> indices on separate cache lines (alignas(64)). Memory orders as in
 *     exercise 03.
 *   - No heap, no exceptions, no RTTI. T must be copyable (state that with a static_assert on
 *     std::is_copy_assignable_v<T>).
 *   - A non-power-of-two N must fail to compile. The checks only uses valid sizes, so try N = 6
 *     yourself.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <thread>
#include <type_traits>
#include <unistd.h>

/* ===================== YOUR CODE ===================== */

// TODO: implement the SPSC queue (see the comment at the top).
template <typename T, std::size_t N>
class SpscQueue {
public:
    bool try_push(const T& v) {
        (void)v;
        return false;
    }
    std::optional<T> try_pop() { return std::nullopt; }
    std::size_t size_approx() const { return 0; }
    static constexpr std::size_t capacity() { return N; }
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

// An unimplemented queue makes the producer spin forever: fail, don't hang.
[[maybe_unused]] static const unsigned kWatchdog = alarm(30);

struct Frame {
    std::uint32_t seq;
    std::uint32_t crc;
};

static void test_capacity_and_order(void) {
    SpscQueue<int, 8> q;
    static_assert(SpscQueue<int, 8>::capacity() == 8);
    for (int i = 0; i < 8; ++i) {
        check(q.try_push(i), __LINE__);
    }
    check(!q.try_push(8), __LINE__);
    check_eq((uintmax_t)q.size_approx(), 8u, __LINE__);
    for (int i = 0; i < 8; ++i) {
        auto v = q.try_pop();
        check(v.has_value() && *v == i, __LINE__);
    }
    check(!q.try_pop().has_value(), __LINE__);
}

static void test_concurrent_frames(void) {
    static SpscQueue<Frame, 128> q;
    constexpr std::uint32_t kN = 300000;
    std::thread prod([] {
        for (std::uint32_t i = 1; i <= kN; ++i) {
            while (!q.try_push(Frame{i, i ^ 0xA5A5A5A5u})) {
                std::this_thread::yield();
            }
        }
    });
    std::uint32_t expect = 1;
    int bad = 0;
    while (expect <= kN) {
        if (auto f = q.try_pop()) {
            bad += (f->seq != expect) || (f->crc != (expect ^ 0xA5A5A5A5u));
            ++expect;
        }
    }
    prod.join();
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("capacity and order", test_capacity_and_order);
    run("concurrent frames", test_concurrent_frames);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. static_assert(N >= 2 && (N & (N - 1)) == 0, "N must be a power of two");
 *
 * 2. size_approx: head_.load(acquire) - tail_.load(acquire). It can be stale by the time the
 *    caller looks, which is why it's "approx".
 *
 * 3. Construct T in place only if you need non-default-constructible types. For this exercise a
 *    std::array<T, N> member is fine.
 *
 * FOLLOW-UP QUESTIONS
 *   - How would you support move-only types and avoid default-constructing every slot? (Raw
 *     aligned storage plus placement new, as in 03_memory_deep_dive/07_pools.)
 *   - How do boost::lockfree::spsc_queue and folly::ProducerConsumerQueue differ from this?
 */
