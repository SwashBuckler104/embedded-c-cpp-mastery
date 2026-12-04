/*
 * Exercise 06 - interview (15-20 min) - Find the bug: the SPSC queue that works on x86
 *
 * A colleague's SPSC queue passes every test on their x86 laptop. On the dual-core target, the
 * consumer occasionally reads a slot before the producer's data lands. The code in
 * exercise.cpp uses atomics, so what's wrong?
 *
 *     // producer only: false if full
 *     bool q_push(Queue &q, uint64_t v);
 *     // consumer only: false if empty
 *     bool q_pop(Queue &q, uint64_t &out);
 *
 * Fix it with the minimum change.
 *
 * x86 hides this bug, so the checks pass even with it. ThreadSanitizer (-fsanitize=thread)
 * sees it on any machine and reports a data race on the buffer. This exercise is in C++
 * because ThreadSanitizer does not work with C11 <threads.h> on GCC 11 and Clang 14.
 * atomic<unsigned> works like C11 atomic_uint: load and store take the same memory_order
 * values, so the fix is the same in the C queue of exercise 03.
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

constexpr unsigned Q_CAP = 32;
struct Queue {
    uint64_t buf[Q_CAP];
    alignas(64) atomic<unsigned> head;
    alignas(64) atomic<unsigned> tail;
};

/* ===================== YOUR CODE ===================== */

void q_init(Queue &q) {
    q.head.store(0u, memory_order_relaxed);
    q.tail.store(0u, memory_order_relaxed);
}

bool q_push(Queue &q, uint64_t v) {
    const unsigned head = q.head.load(memory_order_relaxed);
    const unsigned tail = q.tail.load(memory_order_relaxed);
    if (head - tail == Q_CAP) {
        return false;
    }
    q.buf[head % Q_CAP] = v;
    q.head.store(head + 1u, memory_order_relaxed);
    return true;
}

bool q_pop(Queue &q, uint64_t &out) {
    const unsigned tail = q.tail.load(memory_order_relaxed);
    const unsigned head = q.head.load(memory_order_relaxed);
    if (head == tail) {
        return false;
    }
    out = q.buf[tail % Q_CAP];
    q.tail.store(tail + 1u, memory_order_relaxed);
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

static Queue s_q;
constexpr uint64_t N = 300000;

static void producer() {
    for (uint64_t v = 1; v <= N; v++) {
        while (!q_push(s_q, v * 0x9E3779B97F4A7C15ull)) {
            this_thread::yield();
        }
    }
}

static void test_stream_is_intact(void) {
    q_init(s_q);
    thread t(producer);
    int bad = 0;
    for (uint64_t expect = 1; expect <= N;) {
        uint64_t v;
        if (q_pop(s_q, v)) {
            bad += (v != expect * 0x9E3779B97F4A7C15ull);
            expect++;
        }
    }
    t.join();
    check_eq(static_cast<uintmax_t>(bad), 0, __LINE__);
}

int main(void) {
    run("stream is intact", test_stream_is_intact);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Look at the memory order on each index store and on each load of the other side's index.
 *
 * 2. relaxed makes the index update atomic, but lets the CPU and compiler make it visible before
 *    the slot write it was supposed to publish.
 *
 * 3. Publishing stores need release, and the loads that observe them need acquire. Each side's
 *    load of its own index can stay relaxed.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does it work on x86 anyway? (x86-TSO doesn't reorder stores with stores, or loads with
 *     loads, in hardware. Only the compiler could break it, and at -O0 it doesn't.)
 *   - What does the fixed version cost on x86? On ARMv8? (x86: nothing extra. ARMv8: STLR/LDAR
 *     instead of STR/LDR.)
 */
