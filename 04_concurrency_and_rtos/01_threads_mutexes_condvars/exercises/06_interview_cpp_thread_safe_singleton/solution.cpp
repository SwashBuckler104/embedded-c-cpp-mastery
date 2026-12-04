/*
 * Solution 06 - A thread-safe singleton in C++
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.cpp -o solution && ./solution
 */

#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

class Logger {
public:
    static Logger& instance();
    void log(int value);
    int count() const;
    static int constructions();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    Logger();
    mutable std::mutex mutex_;
    std::array<int, 64> ring_{};
    int count_ = 0;
};

/* ===================== SOLUTION ===================== */

namespace {
std::atomic<int> g_constructions{0};
}

Logger::Logger() { ++g_constructions; }

int Logger::constructions() { return g_constructions.load(); }

Logger& Logger::instance() {
    // C++11 "magic static": initialised exactly once, thread-safely, on first call.
    static Logger s_instance;
    return s_instance;
}

void Logger::log(int value) {
    const std::lock_guard<std::mutex> lock(mutex_);
    ring_[static_cast<unsigned>(count_) % ring_.size()] = value;
    ++count_;
}

int Logger::count() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return count_;
}

/* ============ CHECKS (same as exercise.cpp) ============ */

static int failures = 0;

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

static void test_one_instance_across_threads(void) {
    std::vector<std::thread> threads;
    Logger* seen[8] = {};
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([t, &seen] {
            Logger& l = Logger::instance();
            seen[t] = &l;
            for (int i = 0; i < 1000; ++i) {
                l.log(i);
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }
    for (int t = 1; t < 8; ++t) {
        check_ptr(seen[t], seen[0], __LINE__);
    }
    check_eq((uintmax_t)(Logger::constructions()), 1, __LINE__);
    check_eq((uintmax_t)(Logger::instance().count()), 8000, __LINE__);
}

int main(void) {
    run("one instance across threads", test_one_instance_across_threads);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
