/*
 * Exercise 05 - core (20 min) - Reference counting with the right memory orders
 *
 * A camera frame buffer is shared by several consumers (detector, logger, streamer). Each
 * consumer retains it while using it and releases it when done. The last release returns the
 * buffer to its pool. This is what shared_ptr and many zero-copy frameworks (ROS 2 loaned
 * messages, GStreamer buffers) do inside.
 *
 *     struct SharedBuf {
 *         atomic<unsigned> refs;
 *         // called exactly once, by the last release
 *         void (*destroy)(SharedBuf *self);
 *         uint8_t data[64];
 *     };
 *
 *     // refs = 1
 *     void sb_init(SharedBuf *b, void (*destroy)(SharedBuf *));
 *     void sb_retain(SharedBuf *b);
 *     void sb_release(SharedBuf *b);
 *
 * RULES
 *   - retain: an increment with relaxed ordering. Taking a reference needs no ordering, because
 *     you already hold one.
 *   - release: a decrement whose release half publishes this owner's writes, and whose acquire
 *     half lets the last owner see everyone else's writes before calling destroy. Use acq_rel on
 *     the decrement. The textbook alternative (a release decrement, then
 *     atomic_thread_fence(memory_order_acquire) in the last owner) is equivalent, but
 *     ThreadSanitizer doesn't model standalone fences and reports a false race, so use acq_rel
 *     here.
 *   - destroy runs exactly once.
 *
 * The check-then-act bug in the stub can show up as a wrong count. The missing ordering never
 * shows on x86, whose hardware keeps memory operations in order here, but ThreadSanitizer
 * (-fsanitize=thread) reports it on any machine. This exercise is in C++ because
 * ThreadSanitizer does not work with C11 <threads.h> on GCC 11 and Clang 14. atomic<unsigned>
 * works like C11 atomic_uint: fetch_add and fetch_sub take the same memory_order values.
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

struct SharedBuf {
    atomic<unsigned> refs;
    void (*destroy)(SharedBuf *self);
    uint8_t data[64];
};

/* ===================== YOUR CODE ===================== */

void sb_init(SharedBuf *b, void (*destroy)(SharedBuf *)) {
    b->refs.store(1u, memory_order_relaxed);
    b->destroy = destroy;
}

void sb_retain(SharedBuf *b) {
    b->refs.fetch_add(1u, memory_order_relaxed);
}

void sb_release(SharedBuf *b) {
    // TODO: check-then-act race (two threads can both see 1) and no ordering
    if (b->refs.load(memory_order_relaxed) == 1u) {
        b->destroy(b);
    } else {
        b->refs.fetch_sub(1u, memory_order_relaxed);
    }
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. if (b->refs.fetch_sub(1u, memory_order_acq_rel) == 1u) { b->destroy(b); }
 *
 * 2. fetch_sub returns the value before subtracting, so 1 means "I was the last owner".
 *
 * 3. Why not relaxed everywhere? The thread that destroys the buffer could reset or reuse it while
 *    another thread's last write to data isn't yet visible to it. ThreadSanitizer reports that
 *    as a race between the writer and destroy.
 *
 * FOLLOW-UP QUESTION
 *   - Write sb_release in C: atomic_fetch_sub_explicit(&b->refs, 1u, memory_order_acq_rel).
 */
