/*
 * Solution 07 - A pool shared by an ISR and a task
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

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

void *ipool_alloc(ipool_t *p) {
    const uint32_t saved = p->ops->enter(); /* nothing else may touch the list now */
    void *blk = p->head;
    if (blk != NULL) {
        memcpy(&p->head, blk, sizeof p->head);
        p->free_count--;
    }
    p->ops->exit(saved);                    /* restore, don't blindly enable */
    return blk;
}

void ipool_free(ipool_t *p, void *blk) {
    if (blk == NULL) {
        return;
    }
    const uint32_t saved = p->ops->enter();
    memcpy(blk, &p->head, sizeof p->head);
    p->head = blk;
    p->free_count++;
    p->ops->exit(saved);
}

size_t ipool_free_count(const ipool_t *p) {
    /* A single aligned word read; callers use it for diagnostics only. */
    const uint32_t saved = p->ops->enter();
    const size_t n = p->free_count;
    p->ops->exit(saved);
    return n;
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
