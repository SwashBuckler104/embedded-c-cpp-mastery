/*
 * Exercise 06 - interview (15-20 min) - A thread-safe singleton in C++
 *
 * "Write a thread-safe singleton" is a classic, and the follow-ups are what count. Implement
 * Logger::instance() so that exactly one Logger is ever constructed, even when many threads
 * call it for the first time simultaneously, and make log() thread-safe.
 *
 *     class Logger {
 *     public:
 *         static Logger& instance();
 *         void log(int value);          // thread-safe: append to an internal fixed-size ring
 *         int  count() const;           // number of log() calls so far
 *         static int constructions();   // how many Logger objects were ever created
 *     };
 *
 * RULES
 *   - No heap allocation in instance().
 *   - Builds with -fno-exceptions -fno-rtti, and must be TSan-clean.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

namespace {
std::atomic<int> g_constructions{0};
}

Logger::Logger() { ++g_constructions; }

int Logger::constructions() { return g_constructions.load(); }

Logger& Logger::instance() {
    // TODO: a new object on every call (and a leak). Return one shared instance.
    static thread_local Logger* p = nullptr;
    p = new Logger();
    return *p;
}

void Logger::log(int value) {
    ring_[static_cast<unsigned>(count_) % ring_.size()] = value; // TODO: not thread-safe
    ++count_;
}

int Logger::count() const { return count_; }

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Since C++11, initialising a function-local static is guaranteed to happen exactly once, even
 *    under concurrency. The compiler emits a guard variable and a lock (__cxa_guard_acquire).
 *
 * 2. static Logger& instance() { static Logger s; return s; }. That's the "Meyers singleton".
 *
 * 3. log() mutates shared state, so protect it with a std::mutex member (mutable if count() locks
 *    it too).
 *
 * FOLLOW-UP QUESTIONS
 *   - Many embedded toolchains build with -fno-threadsafe-statics to save code and avoid needing
 *     an RTOS mutex in the runtime. What breaks, and what do you do instead? (Construct
 *     singletons explicitly during single-threaded init, before the scheduler starts.)
 *   - Why are singletons often discouraged? (Hidden global state, hard to test, unclear
 *     initialisation order across translation units. Prefer dependency injection, see
 *     09_system_architecture.)
 *   - The C equivalent: pthread_once / C11 call_once.
 */
