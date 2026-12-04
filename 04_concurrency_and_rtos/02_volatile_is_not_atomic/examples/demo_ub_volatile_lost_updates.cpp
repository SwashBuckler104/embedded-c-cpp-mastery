/*
 * demo_ub_volatile_lost_updates.cpp - DELIBERATE undefined behaviour: volatile counter, two threads
 *
 * Two threads (standing in for an ISR and the main loop) each add 200000 to a volatile
 * counter. The result is usually less than 400000. volatile only makes the compiler perform
 * every load and store you wrote; `counter++` is still load, add, store, and the other thread
 * can run between them. volatile also adds no memory barrier, so on a multicore chip it
 * orders nothing. It is still a data race, which TSan reports as
 * "WARNING: ThreadSanitizer: data race". The fix is atomic_fix.c.
 *
 * volatile means the same in C and C++. This demo is C++ only because TSan (in GCC 11 and
 * Clang 14) does not support C11 <threads.h>.
 *
 * EMB-EXPECT(tsan): ThreadSanitizer: data race
 *
 * Build and run (with the sanitizer that catches it):
 *   g++ -std=c++20 -Wall -Wextra -g -O0 -fsanitize=thread demo_ub_volatile_lost_updates.cpp -o demo_ub_volatile_lost_updates && setarch -R ./demo_ub_volatile_lost_updates
 */
#include <cstdio>
#include <thread>

using namespace std;

static volatile unsigned s_counter;

static void bump() {
    for (int i = 0; i < 200000; i++) {
        s_counter = s_counter + 1; // UB: load, add, store - three steps, not one
    }
}

int main() {
    thread a(bump);
    thread b(bump);
    a.join();
    b.join();
    const unsigned total = s_counter;
    printf("volatile counter = %u of 400000  (%s)\n", total,
           total == 400000u ? "lucky this time" : "updates were lost");
    return 0;
}
