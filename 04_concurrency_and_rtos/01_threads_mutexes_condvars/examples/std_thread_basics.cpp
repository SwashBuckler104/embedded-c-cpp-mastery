/*
 * std_thread_basics.cpp - the same tools in C++: threads, RAII locks, condition variables
 *
 * std::thread starts a thread from any callable (often a lambda). std::jthread (C++20) joins
 * by itself when it goes out of scope. A lock object (std::lock_guard, std::scoped_lock,
 * std::unique_lock) locks a mutex in its constructor and unlocks it in its destructor, so
 * the mutex is released on every path out of the block. In C++17 use std::thread and call
 * join() yourself.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g std_thread_basics.cpp -o std_thread_basics && ./std_thread_basics
 */
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

using namespace std;

int main() {
    printf("--- 1. lock_guard protects a shared counter ---\n");
    mutex m;
    unsigned long counter = 0;
    {
        vector<jthread> workers;
        for (int t = 0; t < 4; ++t) {
            workers.emplace_back([&] {
                for (int i = 0; i < 10000; ++i) {
                    const lock_guard<mutex> lock(m); // unlocks at the end of each pass
                    ++counter;
                }
            });
        }
    } // the jthreads join here, in their destructors
    printf("counter = %lu  (4 threads x 10000, none lost)\n", counter);

    printf("\n--- 2. scoped_lock takes two mutexes without deadlock ---\n");
    mutex a;
    mutex b;
    int x = 0;
    thread t1([&] {
        for (int i = 0; i < 1000; ++i) {
            const scoped_lock lock(a, b); // locks both with a deadlock-avoiding algorithm
            ++x;
        }
    });
    thread t2([&] {
        for (int i = 0; i < 1000; ++i) {
            const scoped_lock lock(b, a); // opposite order is still safe here
            ++x;
        }
    });
    t1.join();
    t2.join();
    printf("x = %d  (2 threads x 1000)\n", x);

    printf("\n--- 3. condition_variable with a predicate ---\n");
    condition_variable cv;
    bool ready = false;
    int data = 0;
    thread producer([&] {
        {
            const lock_guard<mutex> lock(m);
            data = 7;
            ready = true;
        }
        cv.notify_one(); // notifying after unlocking is fine and avoids a wasted wakeup
    });
    unique_lock<mutex> lock(m); // unique_lock, because wait() must unlock it
    cv.wait(lock, [&] { return ready; }); // this overload is the while loop from C
    printf("data = %d  (read after the predicate became true)\n", data);
    lock.unlock();
    producer.join();
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. lock_guard protects a shared counter ---
 *   counter = 40000  (4 threads x 10000, none lost)
 *
 *   --- 2. scoped_lock takes two mutexes without deadlock ---
 *   x = 2000  (2 threads x 1000)
 *
 *   --- 3. condition_variable with a predicate ---
 *   data = 7  (read after the predicate became true)
 */
