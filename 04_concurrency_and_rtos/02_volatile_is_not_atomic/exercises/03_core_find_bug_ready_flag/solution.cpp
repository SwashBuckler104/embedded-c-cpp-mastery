/*
 * Solution 03 - Find the bug: publishing data with a volatile flag
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread solution.cpp -o solution && setarch -R ./solution
 *
 * The bug: volatile does not order the sample writes before the flag write, for the compiler
 * or for the CPU, and the plain accesses are a data race. The fix: an atomic flag, stored with
 * release after writing the sample and loaded with acquire before reading it. Each direction
 * of the hand-off (full and empty) is a release/acquire pair.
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

/* ===================== SOLUTION ===================== */

static Sample s_slot;
static atomic<bool> s_full{false};

void mailbox_publish(const Sample &s) {
    // acquire: the consumer's copy of the previous sample happens-before our overwrite
    while (s_full.load(memory_order_acquire)) {
        this_thread::yield();
    }
    s_slot = s;
    // release: the sample writes above become visible before the flag
    s_full.store(true, memory_order_release);
}

bool mailbox_take(Sample &out) {
    // acquire: seeing true guarantees we also see the producer's sample writes
    if (!s_full.load(memory_order_acquire)) {
        return false;
    }
    out = s_slot;
    s_full.store(false, memory_order_release);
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
