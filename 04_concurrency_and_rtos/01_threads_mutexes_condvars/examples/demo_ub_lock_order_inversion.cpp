/*
 * demo_ub_lock_order_inversion.cpp - DELIBERATE bug: two threads take two locks in opposite order
 *
 * Thread 1 locks A then B. Thread 2 locks B then A. If each gets its first lock before the
 * other gets its second, both wait forever: a deadlock.
 *
 *   thread 1: lock(A) ............ lock(B)  waits for thread 2
 *   thread 2:          lock(B) ... lock(A)  waits for thread 1
 *
 * This program runs the threads one after the other, so it never actually hangs. TSan's
 * deadlock detector still reports "lock-order-inversion (potential deadlock)": it records
 * which lock was held when another was taken, and finds the cycle A -> B -> A.
 * Fix: one global lock order (always A before B), documented next to the mutexes. The bug
 * is the same with C11 mtx_t; this demo is C++ so that TSan can check it.
 *
 * EMB-EXPECT(tsan): lock-order-inversion
 *
 * Build and run (with the sanitizer that catches it):
 *   g++ -std=c++20 -Wall -Wextra -g -O0 -fsanitize=thread demo_ub_lock_order_inversion.cpp -o demo_ub_lock_order_inversion && setarch -R ./demo_ub_lock_order_inversion
 */
#include <cstdio>
#include <mutex>
#include <thread>

using namespace std;

static mutex s_a;
static mutex s_b;

static void a_then_b() {
    s_a.lock();
    s_b.lock();
    s_b.unlock();
    s_a.unlock();
}

static void b_then_a() {
    s_b.lock(); // opposite order: this is the bug
    s_a.lock();
    s_a.unlock();
    s_b.unlock();
}

int main() {
    thread t1(a_then_b);
    t1.join();
    thread t2(b_then_a);
    t2.join();
    printf("no deadlock this time  (the threads did not overlap; next time they might)\n");
    return 0;
}
