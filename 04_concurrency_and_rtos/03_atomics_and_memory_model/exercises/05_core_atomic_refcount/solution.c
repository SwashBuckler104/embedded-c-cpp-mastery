/*
 * Solution 05 - Reference counting with the right memory orders
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void sb_init(shared_buf_t *b, void (*destroy)(shared_buf_t *)) {
    atomic_init(&b->refs, 1u);
    b->destroy = destroy;
}

void sb_retain(shared_buf_t *b) {
    /* We already own a reference, so nothing needs ordering. */
    atomic_fetch_add_explicit(&b->refs, 1u, memory_order_relaxed);
}

void sb_release(shared_buf_t *b) {
    /* acq_rel: the release half publishes our writes to the buffer; the acquire
     * half (which matters only for the last owner) makes every other owner's
     * writes visible before the buffer is torn down. The classic alternative,
     * a release decrement plus atomic_thread_fence(acquire) in the last owner,
     * is equivalent, but ThreadSanitizer doesn't model standalone fences and
     * would report a false race. */
    if (atomic_fetch_sub_explicit(&b->refs, 1u, memory_order_acq_rel) == 1u) {
        b->destroy(b);
    }
}

/* ============ CHECKS (same as exercise.c) ============ */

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
