/*
 * Solution 06 - Find the bug: the SPSC queue that works on x86
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread solution.cpp -o solution && setarch -R ./solution
 *
 * The bug: every index store and load was relaxed, so nothing ordered the slot write before
 * the index that publishes it. The fix: each side stores its own index with release and loads
 * the other side's index with acquire.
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

/* ===================== SOLUTION ===================== */

void q_init(Queue &q) {
    q.head.store(0u, memory_order_relaxed);
    q.tail.store(0u, memory_order_relaxed);
}

bool q_push(Queue &q, uint64_t v) {
    const unsigned head = q.head.load(memory_order_relaxed);
    const unsigned tail = q.tail.load(memory_order_acquire); // the slot has been freed
    if (head - tail == Q_CAP) {
        return false;
    }
    q.buf[head % Q_CAP] = v;
    q.head.store(head + 1u, memory_order_release); // publish the data
    return true;
}

bool q_pop(Queue &q, uint64_t &out) {
    const unsigned tail = q.tail.load(memory_order_relaxed);
    const unsigned head = q.head.load(memory_order_acquire); // the data is visible
    if (head == tail) {
        return false;
    }
    out = q.buf[tail % Q_CAP];
    q.tail.store(tail + 1u, memory_order_release); // done reading the slot
    return true;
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
