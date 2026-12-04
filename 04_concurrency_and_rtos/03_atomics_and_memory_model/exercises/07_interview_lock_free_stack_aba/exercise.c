/*
 * Exercise 07 - interview (40-60 min) - A lock-free stack, and the ABA problem
 *
 * A Treiber stack is the classic lock-free structure: push and pop are a compare-and-swap on
 * the head. Here it manages indices into a fixed node pool (no heap), which is also how
 * lock-free free lists in RTOS kernels and DSP runtimes are built.
 *
 * The naive version has the ABA problem:
 *
 *      head -> A -> B -> C
 *      T1: pop reads head = A, next = B, then is preempted
 *      T2: pops A, pops B, pushes A back            head -> A -> C   (B is in use elsewhere!)
 *      T1: CAS(head, A, B) SUCCEEDS (head is A again) head -> B  ... but B is not free: corruption
 *
 * The fix is a tag (version counter) stored next to the index in the same atomic word. Every
 * successful push or pop increments it, so T1's CAS fails because the tag moved on.
 *
 *     #define LFS_CAP 256u
 *     #define LFS_NIL 0xFFFFFFFFu
 *     typedef struct {
 *         _Atomic uint64_t head;          // low 32 bits: top index (LFS_NIL = empty), high 32: tag
 *         _Atomic uint32_t next[LFS_CAP]; // next[i]: the node below i
 *     } lfstack_t;
 *
 *     void     lfs_init(lfstack_t *s);                    // empty stack, tag 0
 *     void     lfs_push(lfstack_t *s, uint32_t idx);
 *     bool     lfs_pop(lfstack_t *s, uint32_t *idx);       // false if empty
 *     uint32_t lfs_tag(const lfstack_t *s);                // tag of the current head
 *
 * RULES
 *   - Lock-free: CAS loops only. next[] entries are atomics (a pop reads next[top] while another
 *     thread may be re-pushing that node, so plain reads would be a data race).
 *   - Every successful push and pop increments the tag by exactly 1. The checks test this.
 *   - Push publishes with release (the node's data written before the push is visible to the
 *     popper), and pop uses acquire.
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

/* ===================== YOUR CODE ===================== */

void lfs_init(lfstack_t *s) {
    atomic_init(&s->head, (uint64_t)LFS_NIL);
    for (uint32_t i = 0; i < LFS_CAP; i++) {
        atomic_init(&s->next[i], LFS_NIL);
    }
}

/* TODO: no tag, so this has the ABA problem described in the comment at the top. */
void lfs_push(lfstack_t *s, uint32_t idx) {
    uint64_t old = atomic_load(&s->head);
    do {
        atomic_store_explicit(&s->next[idx], (uint32_t)old, memory_order_relaxed);
    } while (!atomic_compare_exchange_weak(&s->head, &old, (uint64_t)idx));
}

bool lfs_pop(lfstack_t *s, uint32_t *idx) {
    uint64_t old = atomic_load(&s->head);
    for (;;) {
        const uint32_t top = (uint32_t)old;
        if (top == LFS_NIL) {
            return false;
        }
        const uint32_t nxt = atomic_load_explicit(&s->next[top], memory_order_relaxed);
        if (atomic_compare_exchange_weak(&s->head, &old, (uint64_t)nxt)) {
            *idx = top;
            return true;
        }
    }
}

uint32_t lfs_tag(const lfstack_t *s) {
    (void)s;
    return 0; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Pack and unpack: make(idx, tag) = ((uint64_t)tag << 32) | idx, idx = (uint32_t)w, tag =
 *    (uint32_t)(w >> 32).
 *
 * 2. Push: old = load(head), then next[idx] = index(old) (relaxed), then CAS(head, &old, make(idx,
 *    tag(old) + 1)) with release on success, and retry on failure.
 *
 * 3. Pop: old = load(head, acquire). If empty, return false. nxt = next[index(old)] (relaxed),
 *    then CAS(head, &old, make(nxt, tag(old) + 1)) (acq_rel). If nxt was read from a node that
 *    changed meanwhile, the tag guarantees the CAS fails.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does a 32-bit tag only make ABA astronomically unlikely rather than impossible?
 *   - On Cortex-M3+, LDREX/STREX (load-linked/store-conditional) avoids ABA by construction for a
 *     single word. Why? (Any write to the monitored address breaks the reservation.)
 *   - Hazard pointers and epoch-based reclamation solve the related memory-reclamation problem
 *     for heap nodes. What's that problem?
 */
