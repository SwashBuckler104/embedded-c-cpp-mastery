/*
 * Exercise 07 - interview (25-30 min) - A pool shared by an ISR and a task
 *
 * "A UART receive ISR allocates message buffers from a pool, and a processing task frees them.
 * Make the pool safe." On a single-core MCU the answer is a short critical section around the
 * free-list update. On Cortex-M that means saving PRIMASK and disabling interrupts, then
 * restoring the saved value, which makes the critical section safe to nest.
 *
 * The platform's critical-section primitives are injected so the pool is testable on the host:
 *
 *     typedef struct {
 *         uint32_t (*enter)(void);         // disable interrupts, return the previous state
 *         void (*exit)(uint32_t previous); // restore exactly that state
 *     } crit_ops_t;
 *
 *     bool  ipool_init(ipool_t *p, void *mem, size_t mem_size, size_t block_size,
 *                      const crit_ops_t *ops);
 *     void *ipool_alloc(ipool_t *p);           // callable from ISR and task context
 *     void  ipool_free(ipool_t *p, void *blk); // callable from ISR and task context
 *     size_t ipool_free_count(const ipool_t *p);
 *
 * RULES
 *   - Every read-modify-write of the free list and the counter happens between one enter() and
 *     its matching exit(saved).
 *   - Keep the critical section minimal: no loops, no memset, no calls other than the list
 *     update.
 *   - Pass exit the value enter returned. Don't call a hard "enable interrupts", or a call made
 *     with interrupts already disabled would re-enable them.
 *
 *   The checks test the pairing and nesting with a fake, then hammer the pool from two real
 *   threads. In the thread check, enter/exit are a mutex, standing in for "interrupts
 *   disabled". Try it with -fsanitize=thread instead of address,undefined too.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t (*enter)(void);
    void (*exit)(uint32_t previous);
} crit_ops_t;
typedef struct {
    void *head;
    size_t block_size;
    size_t free_count;
    const crit_ops_t *ops;
} ipool_t;
void *ipool_alloc(ipool_t *p);

/* ===================== YOUR CODE ===================== */

bool ipool_init(ipool_t *p, void *mem, size_t mem_size, size_t block_size, const crit_ops_t *ops) {
    size_t bs = block_size < sizeof(void *) ? sizeof(void *) : block_size;
    bs = (bs + alignof(void *) - 1u) & ~(alignof(void *) - 1u);
    const size_t count = mem_size / bs;
    if (mem == NULL || ops == NULL || count == 0u) {
        return false;
    }
    uint8_t *base = mem;
    for (size_t i = 0; i < count; i++) {
        void *next = (i + 1u < count) ? (void *)(base + (i + 1u) * bs) : NULL;
        memcpy(base + i * bs, &next, sizeof next);
    }
    p->head = base;
    p->block_size = bs;
    p->free_count = count;
    p->ops = ops;
    return true;
}

/* TODO: protect these with p->ops->enter()/exit(). */
void *ipool_alloc(ipool_t *p) {
    void *blk = p->head;
    if (blk == NULL) {
        return NULL;
    }
    memcpy(&p->head, blk, sizeof p->head);
    p->free_count--;
    return blk;
}

void ipool_free(ipool_t *p, void *blk) {
    if (blk == NULL) {
        return;
    }
    memcpy(blk, &p->head, sizeof p->head);
    p->head = blk;
    p->free_count++;
}

size_t ipool_free_count(const ipool_t *p) { return p->free_count; }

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

/* ---- fake single-core interrupt mask: tracks pairing and nesting ---- */
static uint32_t s_primask;   /* 1 = interrupts disabled */
static int s_depth;
static int s_enters;
static int s_bad_exit;

static uint32_t fake_enter(void) {
    const uint32_t prev = s_primask;
    s_primask = 1u;
    s_depth++;
    s_enters++;
    return prev;
}
static void fake_exit(uint32_t prev) {
    if (s_depth <= 0) {
        s_bad_exit++;
    }
    s_depth--;
    s_primask = prev;
}
static const crit_ops_t kFake = {fake_enter, fake_exit};

static _Alignas(16) uint8_t s_mem[64 * 32];

static void test_every_operation_is_inside_a_balanced_critical_section(void) {
    ipool_t p;
    if (!check(ipool_init(&p, s_mem, 4 * 32, 32, &kFake), __LINE__)) return;
    s_enters = 0;
    void *a = ipool_alloc(&p);
    void *b = ipool_alloc(&p);
    if (!check(a && b, __LINE__)) return;
    check(s_enters >= 2, __LINE__);
    ipool_free(&p, a);
    ipool_free(&p, b);
    check(s_enters >= 4, __LINE__);
    check_eq((uintmax_t)s_depth, 0, __LINE__);
    check_eq((uintmax_t)s_bad_exit, 0, __LINE__);
    check_eq((uintmax_t)s_primask, 0u, __LINE__);
}

static void test_nested_call_restores_disabled_state(void) {
    ipool_t p;
    if (!check(ipool_init(&p, s_mem, 4 * 32, 32, &kFake), __LINE__)) return;
    const uint32_t outer = fake_enter(); /* caller already has interrupts disabled */
    void *a = ipool_alloc(&p);
    check_eq((uintmax_t)s_primask, 1u, __LINE__);             /* must NOT have been re-enabled */
    ipool_free(&p, a);
    check_eq((uintmax_t)s_primask, 1u, __LINE__);
    fake_exit(outer);
    check_eq((uintmax_t)s_primask, 0u, __LINE__);
}

static void test_empty_pool_path_also_exits(void) {
    ipool_t p;
    if (!check(ipool_init(&p, s_mem, 32, 32, &kFake), __LINE__)) return; /* one block */
    void *a = ipool_alloc(&p);
    if (!check(a != NULL, __LINE__)) return;
    check(ipool_alloc(&p) == NULL, __LINE__);
    check_eq((uintmax_t)s_depth, 0, __LINE__);
    ipool_free(&p, a);
}

/* ---- two real threads; the mutex stands in for "interrupts disabled" ---- */
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static uint32_t mutex_enter(void) {
    pthread_mutex_lock(&s_lock);
    return 0u;
}
static void mutex_exit(uint32_t prev) {
    (void)prev;
    pthread_mutex_unlock(&s_lock);
}
static const crit_ops_t kMutex = {mutex_enter, mutex_exit};
static ipool_t s_shared;

static void *hammer(void *arg) {
    const uint8_t tag = (uint8_t)(uintptr_t)arg;
    for (int i = 0; i < 20000; i++) {
        uint8_t *blk = ipool_alloc(&s_shared);
        if (blk == NULL) {
            continue;
        }
        memset(blk, tag, 32);
        for (int k = 0; k < 32; k++) {
            if (blk[k] != tag) {
                return (void *)1; /* another thread holds the same block */
            }
        }
        ipool_free(&s_shared, blk);
    }
    return NULL;
}

static void test_two_contexts_never_share_a_block(void) {
    if (!check(ipool_init(&s_shared, s_mem, sizeof s_mem, 32, &kMutex), __LINE__)) return;
    pthread_t t1;
    pthread_t t2;
    pthread_create(&t1, NULL, hammer, (void *)(uintptr_t)0xA1);
    pthread_create(&t2, NULL, hammer, (void *)(uintptr_t)0xB2);
    void *r1 = NULL;
    void *r2 = NULL;
    pthread_join(t1, &r1);
    pthread_join(t2, &r2);
    check(r1 == NULL && r2 == NULL, __LINE__);
    check_eq((uintmax_t)ipool_free_count(&s_shared), (uintmax_t)(sizeof s_mem / 32), __LINE__);
}

int main(void) {
    run("every operation is inside a balanced critical section",
        test_every_operation_is_inside_a_balanced_critical_section);
    run("nested call restores disabled state", test_nested_call_restores_disabled_state);
    run("empty pool path also exits", test_empty_pool_path_also_exits);
    run("two contexts never share a block", test_two_contexts_never_share_a_block);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Start from exercise 03's pool, and wrap the body of alloc and free.
 *
 * 2. const uint32_t s = p->ops->enter(); ...; p->ops->exit(s);, with exactly one exit on every
 *    path, including the "pool empty" early return.
 *
 * 3. On Cortex-M the real ops are __get_PRIMASK(); __disable_irq(); and __set_PRIMASK(s). With
 *    FreeRTOS, use taskENTER_CRITICAL_FROM_ISR()/taskEXIT_CRITICAL_FROM_ISR(s) in ISRs.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why not a mutex? (An ISR can't block on one.)
 *   - Could a lock-free pool (a CAS on the head) replace the critical section? What's the ABA
 *     problem there? (See 04_concurrency_and_rtos/03_atomics_and_memory_model.)
 *   - What's the worst-case interrupt latency this adds?
 */
