/*
 * Exercise 03 - core (15-20 min) - Find the bug: publishing data with a volatile flag
 *
 * A sensor thread fills a sample struct and sets a volatile bool "full" flag. The control
 * thread spins on the flag, copies the sample and clears the flag. On x86 it seems to work. On
 * a dual-core ARM (or with a different optimiser), the consumer sometimes reads a half-written
 * sample.
 *
 *     struct Sample { int32_t x, y, z; uint32_t seq; };
 *     // producer: waits until the slot is empty, then fills it
 *     void mailbox_publish(const Sample &s);
 *     // consumer: true (and the sample) if one was waiting
 *     bool mailbox_take(Sample &out);
 *
 * x86 hides this bug: its hardware keeps stores in order, so the checks pass even with the
 * bug. ThreadSanitizer (-fsanitize=thread) sees it on any machine: it reports a data race on
 * the sample and on the flag. This exercise is in C++ because ThreadSanitizer does not work
 * with C11 <threads.h> on GCC 11 and Clang 14. C++ atomic<T> works like C11 _Atomic: load and
 * store take the same memory_order values.
 *
 * Fix exercise.cpp with atomic<bool>.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise
 *
 *   (setarch -R turns off address randomisation for this run. Linux 6.x randomises more than
 *   ThreadSanitizer can handle.)
 *
 *   You are done when every line says PASS and ThreadSanitizer prints no WARNING.
 *   Then compare with solution.cpp. Stuck? Hints are at the bottom of this file.
 */

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>

using namespace std;

struct Sample {
    int32_t x, y, z;
    uint32_t seq;
};

/* ===================== YOUR CODE ===================== */

static Sample s_slot;
static volatile bool s_full;

void mailbox_publish(const Sample &s) {
    while (s_full) {
        this_thread::yield(); // wait for the consumer to empty the slot
    }
    s_slot = s;
    s_full = true;
}

bool mailbox_take(Sample &out) {
    if (!s_full) {
        return false;
    }
    out = s_slot;
    s_full = false;
    return true;
}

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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

constexpr uint32_t N = 20000;

static void producer() {
    for (uint32_t i = 1; i <= N; i++) {
        const int32_t v = static_cast<int32_t>(i);
        const Sample s = {v, 2 * v, -3 * v, i};
        mailbox_publish(s);
    }
}

static void test_every_sample_whole_and_in_order(void) {
    thread t(producer);
    uint32_t expect = 1;
    int torn = 0;
    int out_of_order = 0;
    while (expect <= N) {
        Sample s;
        if (mailbox_take(s)) {
            const int32_t q = static_cast<int32_t>(s.seq);
            torn += (s.x != q || s.y != 2 * q || s.z != -3 * q);
            out_of_order += (s.seq != expect);
            expect++;
        } else {
            this_thread::yield();
        }
    }
    t.join();
    check_eq(static_cast<uintmax_t>(torn), 0, __LINE__);
    check_eq(static_cast<uintmax_t>(out_of_order), 0, __LINE__);
}

int main(void) {
    run("every sample whole and in order", test_every_sample_whole_and_in_order);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. volatile stops the compiler caching s_full, but it doesn't order the writes to the sample
 *    before the write to the flag, for the compiler or for the CPU.
 *
 * 2. Make the flag an atomic<bool>. The producer stores true with memory_order_release, after
 *    writing the data. The consumer loads it with memory_order_acquire, before reading the data.
 *
 * 3. The consumer's "slot is free again" store is also a release, and the producer's
 *    wait-for-empty load is an acquire. That stops the producer overwriting a sample the consumer
 *    is still copying.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does it seem to work on x86? (x86's strong ordering keeps stores in order in hardware,
 *     but the compiler may still reorder. ARM's weaker model can reorder in hardware too.)
 *   - On a single-core Cortex-M with an ISR as the producer, is volatile plus a compiler barrier
 *     enough? (Practically yes, since one core sees its own stores in order. Atomics express the
 *     intent portably and cost nothing extra there.)
 *   - Write the fix in C: atomic_bool, atomic_store_explicit and atomic_load_explicit take the
 *     same memory orders.
 */
