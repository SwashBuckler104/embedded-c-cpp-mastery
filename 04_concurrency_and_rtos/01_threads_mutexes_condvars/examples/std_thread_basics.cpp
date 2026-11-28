// std_thread_basics.cpp - the same tools in C++: std::thread / std::jthread,
// std::mutex with RAII locks, std::scoped_lock for several mutexes at once
// (deadlock-free acquisition), and std::condition_variable with a predicate.
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

#include "emb_test.h"

TEST(lock_guard_protects_counter) {
    std::mutex m;
    std::uint64_t counter = 0;
    {
        std::vector<std::jthread> workers; // C++20: joins automatically in its destructor
        for (int t = 0; t < 4; ++t) {
            workers.emplace_back([&] {
                for (int i = 0; i < 10000; ++i) {
                    const std::lock_guard<std::mutex> lock(m); // unlocks on every path
                    ++counter;
                }
            });
        }
    }
    CHECK_EQ(counter, 40000u);
}

TEST(scoped_lock_takes_two_mutexes_without_deadlock) {
    std::mutex a;
    std::mutex b;
    int x = 0;
    std::thread t1([&] {
        for (int i = 0; i < 1000; ++i) {
            const std::scoped_lock lock(a, b); // deadlock-avoidance algorithm inside
            ++x;
        }
    });
    std::thread t2([&] {
        for (int i = 0; i < 1000; ++i) {
            const std::scoped_lock lock(b, a); // opposite order is still safe
            ++x;
        }
    });
    t1.join();
    t2.join();
    CHECK_EQ(x, 2000);
}

TEST(condition_variable_with_predicate) {
    std::mutex m;
    std::condition_variable cv;
    bool ready = false;
    int data = 0;
    std::thread producer([&] {
        {
            const std::lock_guard<std::mutex> lock(m);
            data = 7;
            ready = true;
        }
        cv.notify_one();
    });
    std::unique_lock<std::mutex> lock(m);
    cv.wait(lock, [&] { return ready; }); // the predicate overload loops for you
    CHECK_EQ(data, 7);
    lock.unlock();
    producer.join();
}
