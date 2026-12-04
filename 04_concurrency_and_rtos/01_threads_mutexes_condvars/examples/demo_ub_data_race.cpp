/*
 * demo_ub_data_race.cpp - DELIBERATE undefined behaviour: two threads increment a plain int
 *
 * A data race is two threads touching the same variable at the same time, at least one of
 * them writing, with nothing ordering them. In C and C++ that is undefined behaviour. In
 * practice `counter++` is three steps (load, add, store), so the two threads overwrite each
 * other's work and increments are lost:
 *
 *   thread A: load 7          add 1 -> 8   store 8
 *   thread B:        load 7   add 1 -> 8            store 8     (one increment lost)
 *
 * ThreadSanitizer (TSan) reports "WARNING: ThreadSanitizer: data race" with both threads'
 * stacks. It reports the race even on a run where the final count happens to be right,
 * because it checks the ordering of accesses, not the result. This demo is C++ because
 * TSan (in GCC 11 and Clang 14) does not support C11 <threads.h>; the race is the same in C.
 * Fix: a mutex around the increment, or an atomic counter (see the 02 and 03 topics).
 *
 * EMB-EXPECT(tsan): ThreadSanitizer: data race
 *
 * Build and run (with the sanitizer that catches it):
 *   g++ -std=c++20 -Wall -Wextra -g -O0 -fsanitize=thread demo_ub_data_race.cpp -o demo_ub_data_race && setarch -R ./demo_ub_data_race
 *
 * `setarch -R` turns off address randomisation for this one run. TSan needs it on Linux 6.x
 * with older compilers, or it stops with "unexpected memory mapping".
 */
#include <cstdio>
#include <thread>

using namespace std;

static int s_counter;

static void work() {
    for (int i = 0; i < 100000; i++) {
        s_counter++; // UB: unsynchronised read-modify-write from two threads
    }
}

int main() {
    thread a(work);
    thread b(work);
    a.join();
    b.join();
    printf("counter = %d  (200000 if no increment was lost)\n", s_counter);
    return 0;
}
