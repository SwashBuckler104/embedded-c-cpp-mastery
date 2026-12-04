/*
 * Solution 07 - A generic blocking queue in C++
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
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

using namespace std;

/* ===================== SOLUTION ===================== */

template <typename T, size_t Capacity>
class BlockingQueue {
    static_assert(Capacity > 0, "capacity must be positive");

public:
    bool push(T value) {
        unique_lock<mutex> lock(mutex_);
        not_full_.wait(lock, [&] { return count_ < Capacity || closed_; });
        if (closed_) {
            return false;
        }
        slots_[(head_ + count_) % Capacity] = move(value);
        ++count_;
        lock.unlock();
        not_empty_.notify_one();
        return true;
    }

    optional<T> pop() {
        unique_lock<mutex> lock(mutex_);
        not_empty_.wait(lock, [&] { return count_ > 0 || closed_; });
        return take(lock);
    }

    template <class Rep, class Period>
    optional<T> pop_for(chrono::duration<Rep, Period> timeout) {
        unique_lock<mutex> lock(mutex_);
        if (!not_empty_.wait_for(lock, timeout, [&] { return count_ > 0 || closed_; })) {
            return nullopt; // timed out
        }
        return take(lock);
    }

    void close() {
        {
            const lock_guard<mutex> lock(mutex_);
            closed_ = true;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

    size_t size() const {
        const lock_guard<mutex> lock(mutex_);
        return count_;
    }

private:
    optional<T> take(unique_lock<mutex>& lock) {
        if (count_ == 0) {
            return nullopt; // closed and drained
        }
        optional<T> v = move(slots_[head_]);
        slots_[head_].reset();
        head_ = (head_ + 1) % Capacity;
        --count_;
        lock.unlock();
        not_full_.notify_one();
        return v;
    }

    mutable mutex mutex_;
    condition_variable not_empty_;
    condition_variable not_full_;
    array<optional<T>, Capacity> slots_{};
    size_t head_ = 0;
    size_t count_ = 0;
    bool closed_ = false;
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

using namespace std::chrono_literals;

static void test_producers_consumers_exact_sum(void) {
    BlockingQueue<uint32_t, 4> q;
    atomic<uint64_t> sum{0};
    atomic<uint32_t> n{0};
    vector<thread> consumers;
    for (int c = 0; c < 2; ++c) {
        consumers.emplace_back([&] {
            while (auto v = q.pop()) {
                sum += *v;
                ++n;
            }
        });
    }
    vector<thread> producers;
    for (uint32_t p = 0; p < 3; ++p) {
        producers.emplace_back([&q, p] {
            for (uint32_t i = 1; i <= 10000; ++i) {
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
    const auto t0 = chrono::steady_clock::now();
    check(!q.pop_for(20ms).has_value(), __LINE__);
    check(chrono::steady_clock::now() - t0 >= 15ms, __LINE__);
    check(q.push(5), __LINE__);
    auto v = q.pop_for(20ms);
    check(v.has_value() && *v == 5, __LINE__);
}

static void test_move_only_and_close(void) {
    BlockingQueue<unique_ptr<int>, 2> q;
    check(q.push(make_unique<int>(42)), __LINE__);
    check_eq((uintmax_t)q.size(), 1u, __LINE__);
    q.close();
    check(!q.push(make_unique<int>(1)), __LINE__);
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
