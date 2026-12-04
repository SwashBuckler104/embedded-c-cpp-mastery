/*
 * Solution 05 - Reference counting with the right memory orders
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread solution.cpp -o solution && setarch -R ./solution
 *
 * One atomic read-modify-write does both the check and the act: fetch_sub returns the old
 * count, so exactly one thread sees 1. acq_rel publishes each owner's writes and lets the last
 * owner see them all before destroy.
 */

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>

using namespace std;

struct SharedBuf {
    atomic<unsigned> refs;
    void (*destroy)(SharedBuf *self);
    uint8_t data[64];
};

/* ===================== SOLUTION ===================== */

void sb_init(SharedBuf *b, void (*destroy)(SharedBuf *)) {
    b->refs.store(1u, memory_order_relaxed);
    b->destroy = destroy;
}

void sb_retain(SharedBuf *b) {
    // We already own a reference, so nothing needs ordering.
    b->refs.fetch_add(1u, memory_order_relaxed);
}

void sb_release(SharedBuf *b) {
    // acq_rel: the release half publishes our writes to the buffer; the acquire half (which
    // matters only for the last owner) makes every other owner's writes visible before the
    // buffer is torn down. The classic alternative, a release decrement plus
    // atomic_thread_fence(acquire) in the last owner, is equivalent, but ThreadSanitizer
    // doesn't model standalone fences and would report a false race.
    if (b->refs.fetch_sub(1u, memory_order_acq_rel) == 1u) {
        b->destroy(b);
    }
}

/* ============ CHECKS (same as exercise.cpp) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

constexpr int CONSUMERS = 6;
constexpr int ROUNDS = 300;
static atomic<int> s_destroyed{0};
static int s_saw_all_writes;

static void on_destroy(SharedBuf *b) {
    s_destroyed.fetch_add(1);
    int all = 1;
    for (int i = 0; i < CONSUMERS; i++) {
        all &= (b->data[i] == 0xAB); // plain reads of every consumer's plain write
    }
    s_saw_all_writes = all;
}

static SharedBuf s_buf;

static void consumer(int id) {
    s_buf.data[id] = 0xAB; // plain write, published by our release
    sb_release(&s_buf);
}

static void test_last_release_destroys_exactly_once_and_sees_all_writes(void) {
    for (int round = 0; round < ROUNDS; round++) {
        s_destroyed.store(0);
        s_saw_all_writes = 0;
        sb_init(&s_buf, on_destroy);
        for (int i = 0; i < CONSUMERS; i++) {
            s_buf.data[i] = 0;
            sb_retain(&s_buf); // the producer hands one reference to each consumer
        }
        thread t[CONSUMERS];
        for (int i = 0; i < CONSUMERS; i++) {
            t[i] = thread(consumer, i);
        }
        sb_release(&s_buf); // the producer drops its own reference
        for (int i = 0; i < CONSUMERS; i++) {
            t[i].join();
        }
        if (s_destroyed.load() != 1 || !s_saw_all_writes) {
            check_eq(static_cast<uintmax_t>(s_destroyed.load()), 1, __LINE__);
            check(s_saw_all_writes, __LINE__);
            return;
        }
    }
}

int main(void) {
    run("last release destroys exactly once and sees all writes",
        test_last_release_destroys_exactly_once_and_sees_all_writes);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
