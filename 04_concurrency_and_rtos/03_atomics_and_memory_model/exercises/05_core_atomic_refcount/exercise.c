/*
 * Exercise 05 - core (20 min) - Reference counting with the right memory orders
 *
 * A camera frame buffer is shared by several consumers (detector, logger, streamer). Each
 * consumer retains it while using it and releases it when done. The last release returns the
 * buffer to its pool. This is what std::shared_ptr and many zero-copy frameworks (ROS 2 loaned
 * messages, GStreamer buffers) do inside.
 *
 *     typedef struct shared_buf {
 *         atomic_uint refs;
 *         void (*destroy)(struct shared_buf *self);   // called exactly once, by the last release
 *         uint8_t data[64];
 *     } shared_buf_t;
 *
 *     void sb_init(shared_buf_t *b, void (*destroy)(shared_buf_t *));  // refs = 1
 *     void sb_retain(shared_buf_t *b);
 *     void sb_release(shared_buf_t *b);
 *
 * RULES
 *   - retain: an increment with relaxed ordering. Taking a reference needs no ordering, because
 *     you already hold one.
 *   - release: a decrement whose release half publishes this owner's writes, and whose acquire
 *     half lets the last owner see everyone else's writes before calling destroy. Use acq_rel on
 *     the decrement. The textbook alternative (a release decrement, then
 *     atomic_thread_fence(memory_order_acquire) in the last owner) is equivalent, but
 *     ThreadSanitizer doesn't model standalone fences and reports a false race, so use acq_rel
 *     here. The checks test this under TSan.
 *   - destroy runs exactly once.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

typedef struct shared_buf {
    atomic_uint refs;
    void (*destroy)(struct shared_buf *self);
    uint8_t data[64];
} shared_buf_t;

/* ===================== YOUR CODE ===================== */

void sb_init(shared_buf_t *b, void (*destroy)(shared_buf_t *)) {
    atomic_init(&b->refs, 1u);
    b->destroy = destroy;
}

void sb_retain(shared_buf_t *b) {
    atomic_fetch_add_explicit(&b->refs, 1u, memory_order_relaxed);
}

void sb_release(shared_buf_t *b) {
    /* TODO: check-then-act race (two threads can both see 1) and no ordering */
    if (atomic_load_explicit(&b->refs, memory_order_relaxed) == 1u) {
        b->destroy(b);
    } else {
        atomic_fetch_sub_explicit(&b->refs, 1u, memory_order_relaxed);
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

enum { CONSUMERS = 6, ROUNDS = 300 };
static atomic_int s_destroyed;
static int s_saw_all_writes;

static void on_destroy(shared_buf_t *b) {
    atomic_fetch_add(&s_destroyed, 1);
    int all = 1;
    for (int i = 0; i < CONSUMERS; i++) {
        all &= (b->data[i] == 0xAB); /* plain reads of every consumer's plain write */
    }
    s_saw_all_writes = all;
}

static shared_buf_t s_buf;

static void *consumer(void *arg) {
    const int id = (int)(intptr_t)arg;
    s_buf.data[id] = 0xAB; /* plain write, published by our release */
    sb_release(&s_buf);
    return NULL;
}

static void test_last_release_destroys_exactly_once_and_sees_all_writes(void) {
    for (int round = 0; round < ROUNDS; round++) {
        atomic_store(&s_destroyed, 0);
        s_saw_all_writes = 0;
        sb_init(&s_buf, on_destroy);
        for (int i = 0; i < CONSUMERS; i++) {
            s_buf.data[i] = 0;
            sb_retain(&s_buf); /* the producer hands one reference to each consumer */
        }
        pthread_t t[CONSUMERS];
        for (intptr_t i = 0; i < CONSUMERS; i++) {
            pthread_create(&t[i], NULL, consumer, (void *)i);
        }
        sb_release(&s_buf); /* the producer drops its own reference */
        for (int i = 0; i < CONSUMERS; i++) {
            pthread_join(t[i], NULL);
        }
        if (atomic_load(&s_destroyed) != 1 || !s_saw_all_writes) {
            check_eq((uintmax_t)atomic_load(&s_destroyed), 1, __LINE__);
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
 * 1. if (atomic_fetch_sub_explicit(&b->refs, 1, memory_order_acq_rel) == 1) { b->destroy(b); }
 *
 * 2. fetch_sub returns the value before subtracting, so 1 means "I was the last owner".
 *
 * 3. Why not relaxed everywhere? The thread that destroys the buffer could reset or reuse it while
 *    another thread's last write to data isn't yet visible to it. TSan reports that as a race
 *    between the writer and destroy.
 */
