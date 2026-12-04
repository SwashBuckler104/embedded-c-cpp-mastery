/*
 * Solution 07 - A lock-free stack, and the ABA problem
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#define LFS_CAP 256u
#define LFS_NIL 0xFFFFFFFFu
typedef struct {
    _Atomic uint64_t head;
    _Atomic uint32_t next[LFS_CAP];
} lfstack_t;

/* ===================== SOLUTION ===================== */

static uint64_t make(uint32_t idx, uint32_t tag) { return ((uint64_t)tag << 32) | idx; }
static uint32_t index_of(uint64_t w) { return (uint32_t)(w & 0xFFFFFFFFu); }
static uint32_t tag_of(uint64_t w) { return (uint32_t)(w >> 32); }

void lfs_init(lfstack_t *s) {
    atomic_init(&s->head, make(LFS_NIL, 0u));
    for (uint32_t i = 0; i < LFS_CAP; i++) {
        atomic_init(&s->next[i], LFS_NIL);
    }
}

void lfs_push(lfstack_t *s, uint32_t idx) {
    uint64_t old = atomic_load_explicit(&s->head, memory_order_relaxed);
    uint64_t desired;
    do {
        atomic_store_explicit(&s->next[idx], index_of(old), memory_order_relaxed);
        desired = make(idx, tag_of(old) + 1u);
        /* release: the node's contents (and next[idx]) are visible to whoever pops it */
    } while (!atomic_compare_exchange_weak_explicit(&s->head, &old, desired, memory_order_release,
                                                    memory_order_relaxed));
}

bool lfs_pop(lfstack_t *s, uint32_t *idx) {
    uint64_t old = atomic_load_explicit(&s->head, memory_order_acquire);
    for (;;) {
        const uint32_t top = index_of(old);
        if (top == LFS_NIL) {
            return false;
        }
        const uint32_t nxt = atomic_load_explicit(&s->next[top], memory_order_relaxed);
        /* If top was popped and re-pushed meanwhile, the tag changed and this fails. */
        if (atomic_compare_exchange_weak_explicit(&s->head, &old, make(nxt, tag_of(old) + 1u),
                                                  memory_order_acq_rel, memory_order_acquire)) {
            *idx = top;
            return true;
        }
    }
}

uint32_t lfs_tag(const lfstack_t *s) {
    return tag_of(atomic_load_explicit(&s->head, memory_order_acquire));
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

/* An ABA-corrupted stack can contain a cycle; never let a broken stub hang. */
__attribute__((constructor)) static void arm_watchdog(void) { alarm(60); }

static lfstack_t s_stack;
static atomic_int s_owner[LFS_CAP]; /* 0 = on the stack, otherwise the owning thread id */
static atomic_int s_violations;
static atomic_uint s_ops;

enum { THREADS = 4, ITER = 100000, NODES = 8 }; /* few nodes: maximal reuse, maximal ABA risk */

static void *churn(void *arg) {
    const int me = (int)(intptr_t)arg;
    for (int i = 0; i < ITER; i++) {
        uint32_t a;
        uint32_t b;
        if (!lfs_pop(&s_stack, &a)) {
            continue;
        }
        atomic_fetch_add(&s_ops, 1u);
        if (atomic_exchange(&s_owner[a], me) != 0) {
            atomic_fetch_add(&s_violations, 1); /* someone else already owns this node */
        }
        const bool got_b = lfs_pop(&s_stack, &b);
        if (got_b) {
            atomic_fetch_add(&s_ops, 1u);
            if (atomic_exchange(&s_owner[b], me) != 0) {
                atomic_fetch_add(&s_violations, 1);
            }
            atomic_store(&s_owner[b], 0);
            lfs_push(&s_stack, b);
            atomic_fetch_add(&s_ops, 1u);
        }
        atomic_store(&s_owner[a], 0);
        lfs_push(&s_stack, a);
        atomic_fetch_add(&s_ops, 1u);
    }
    return NULL;
}

static void test_single_threaded_order_and_tag(void) {
    lfs_init(&s_stack);
    uint32_t v;
    check(!lfs_pop(&s_stack, &v), __LINE__);
    lfs_push(&s_stack, 3);
    lfs_push(&s_stack, 7);
    check(lfs_pop(&s_stack, &v) && v == 7, __LINE__); /* LIFO */
    check(lfs_pop(&s_stack, &v) && v == 3, __LINE__);
    check(!lfs_pop(&s_stack, &v), __LINE__);
    check_eq((uintmax_t)lfs_tag(&s_stack), 4u, __LINE__); /* two pushes + two successful pops */
}

static void test_concurrent_churn_never_hands_out_a_node_twice(void) {
    lfs_init(&s_stack);
    for (uint32_t i = 0; i < NODES; i++) {
        lfs_push(&s_stack, i);
    }
    atomic_store(&s_ops, 0u);
    const uint32_t tag0 = lfs_tag(&s_stack);
    pthread_t t[THREADS];
    for (intptr_t i = 0; i < THREADS; i++) {
        pthread_create(&t[i], NULL, churn, (void *)(i + 1));
    }
    for (int i = 0; i < THREADS; i++) {
        pthread_join(t[i], NULL);
    }
    check_eq((uintmax_t)atomic_load(&s_violations), 0, __LINE__);
    /* one tag step per operation */
    check_eq((uintmax_t)(lfs_tag(&s_stack) - tag0), (uintmax_t)atomic_load(&s_ops), __LINE__);
    uint32_t count = 0;
    uint32_t v;
    while (count <= LFS_CAP && lfs_pop(&s_stack, &v)) { /* bounded: a cycle must not hang */
        count++;
    }
    check_eq((uintmax_t)count, (uintmax_t)NODES, __LINE__); /* nothing lost, nothing duplicated */
}

int main(void) {
    run("single threaded order and tag", test_single_threaded_order_and_tag);
    run("concurrent churn never hands out a node twice",
        test_concurrent_churn_never_hands_out_a_node_twice);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
