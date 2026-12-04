/*
 * Exercise 07 - interview (30-40 min) - A generic blocking queue in C++
 *
 * The C++ version of exercise 03, as interviewers ask it: a templated, bounded, thread-safe
 * queue with blocking push/pop, a timed pop, and close. Implement it in the YOUR CODE
 * section below.
 *
 *     template <typename T, std::size_t Capacity>
 *     class BlockingQueue {
 *     public:
 *         // blocks while full; false if closed
 *         bool push(T value);
 *         // blocks; nullopt when closed and drained
 *         std::optional<T> pop();
 *         template <class Rep, class Period>
 *         // nullopt on timeout
 *         std::optional<T> pop_for(std::chrono::duration<Rep, Period> timeout);
 *         void close();
 *         std::size_t size() const;
 *     };
 *
 * RULES
 *   - Fixed storage (std::array<std::optional<T>, Capacity> or similar): no heap in the queue.
 *   - std::mutex plus two std::condition_variables, using the predicate overloads of
 *     wait/wait_for.
 *   - Works for move-only T (the checks use std::unique_ptr<int>). Builds with -fno-exceptions
 *     -fno-rtti.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

/* ===================== YOUR CODE ===================== */

// TODO: implement a bounded blocking queue.
template <typename T, std::size_t Capacity>
class BlockingQueue {
public:
    bool push(T value) {
        (void)value;
        return false;
    }
    std::optional<T> pop() { return std::nullopt; }
    template <class Rep, class Period>
    std::optional<T> pop_for(std::chrono::duration<Rep, Period> timeout) {
        (void)timeout;
        return std::nullopt;
    }
    void close() {}
    std::size_t size() const { return 0; }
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

using namespace std::chrono_literals;

static void test_producers_consumers_exact_sum(void) {
    BlockingQueue<std::uint32_t, 4> q;
    std::atomic<std::uint64_t> sum{0};
    std::atomic<std::uint32_t> n{0};
    std::vector<std::thread> consumers;
    for (int c = 0; c < 2; ++c) {
        consumers.emplace_back([&] {
            while (auto v = q.pop()) {
                sum += *v;
                ++n;
            }
        });
    }
    std::vector<std::thread> producers;
    for (std::uint32_t p = 0; p < 3; ++p) {
        producers.emplace_back([&q, p] {
            for (std::uint32_t i = 1; i <= 10000; ++i) {
                (void)q.push(p * 10000 + i);
            }
        });
    }
    for (auto& t : producers) {
        t.join();
    }
    q.close();
    for (auto& t : consumers) {
        t.join();
    }
    check_eq((uintmax_t)n.load(), 30000u, __LINE__);
    check_eq((uintmax_t)sum.load(), (uintmax_t)(30000ull * 30001ull / 2ull), __LINE__);
}

static void test_timed_pop_times_out(void) {
    BlockingQueue<int, 2> q;
    const auto t0 = std::chrono::steady_clock::now();
    check(!q.pop_for(20ms).has_value(), __LINE__);
    check(std::chrono::steady_clock::now() - t0 >= 15ms, __LINE__);
    check(q.push(5), __LINE__);
    auto v = q.pop_for(20ms);
    check(v.has_value() && *v == 5, __LINE__);
}

static void test_move_only_and_close(void) {
    BlockingQueue<std::unique_ptr<int>, 2> q;
    check(q.push(std::make_unique<int>(42)), __LINE__);
    check_eq((uintmax_t)q.size(), 1u, __LINE__);
    q.close();
    check(!q.push(std::make_unique<int>(1)), __LINE__);
    auto v = q.pop(); // still drains after close
    check(v.has_value() && **v == 42, __LINE__);
    check(!q.pop().has_value(), __LINE__);
}

int main(void) {
    run("producers consumers exact sum", test_producers_consumers_exact_sum);
    run("timed pop times out", test_timed_pop_times_out);
    run("move only and close", test_move_only_and_close);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. not_full_.wait(lock, [&] { return count_ < Capacity || closed_; });
 *
 * 2. pop_for: if (!not_empty_.wait_for(lock, timeout, [&] { return count_ > 0 || closed_; }))
 *    return std::nullopt;. The predicate overload returns false on timeout.
 *
 * 3. Move values in and out: slots_[tail] = std::move(value); and T v = std::move(*slots_[head]);
 *    slots_[head].reset();.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why use notify_one after push/pop but notify_all in close?
 *   - How would you make pop interruptible by a stop request? (std::condition_variable_any with a
 *     std::stop_token, C++20.)
 *   - What's the real-time cost of std::mutex on Linux (futex; priority inheritance only with
 *     PTHREAD_PRIO_INHERIT)?
 */
