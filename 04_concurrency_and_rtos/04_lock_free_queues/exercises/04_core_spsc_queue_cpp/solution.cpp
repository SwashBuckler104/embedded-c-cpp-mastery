/*
 * Solution 04 - A generic SPSC queue in C++
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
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

using namespace std;

/* ===================== SOLUTION ===================== */

template <typename T, size_t N>
class SpscQueue {
    static_assert(N >= 2 && (N & (N - 1)) == 0, "N must be a power of two");
    static_assert(is_copy_assignable_v<T>, "T must be copy-assignable");

public:
    bool try_push(const T& v) {
        const size_t head = head_.load(memory_order_relaxed);
        if (head - tail_.load(memory_order_acquire) == N) {
            return false;
        }
        buf_[head & (N - 1)] = v;
        head_.store(head + 1, memory_order_release);
        return true;
    }

    optional<T> try_pop() {
        const size_t tail = tail_.load(memory_order_relaxed);
        if (tail == head_.load(memory_order_acquire)) {
            return nullopt;
        }
        optional<T> v{buf_[tail & (N - 1)]};
        tail_.store(tail + 1, memory_order_release);
        return v;
    }

    size_t size_approx() const {
        return head_.load(memory_order_acquire) - tail_.load(memory_order_acquire);
    }

    static constexpr size_t capacity() { return N; }

private:
    array<T, N> buf_{};
    alignas(64) atomic<size_t> head_{0};
    alignas(64) atomic<size_t> tail_{0};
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

// An unimplemented queue makes the producer spin forever: fail, don't hang.
[[maybe_unused]] static const unsigned kWatchdog = alarm(30);

struct Frame {
    uint32_t seq;
    uint32_t crc;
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
    constexpr uint32_t kN = 300000;
    thread prod([] {
        for (uint32_t i = 1; i <= kN; ++i) {
            while (!q.try_push(Frame{i, i ^ 0xA5A5A5A5u})) {
                this_thread::yield();
            }
        }
    });
    uint32_t expect = 1;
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
