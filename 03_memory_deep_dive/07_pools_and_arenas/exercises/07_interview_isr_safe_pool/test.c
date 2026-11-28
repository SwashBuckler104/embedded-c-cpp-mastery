#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(every_operation_is_inside_a_balanced_critical_section) {
    ipool_t p;
    REQUIRE(ipool_init(&p, s_mem, 4 * 32, 32, &kFake));
    s_enters = 0;
    void *a = ipool_alloc(&p);
    void *b = ipool_alloc(&p);
    REQUIRE(a && b);
    CHECK(s_enters >= 2);
    ipool_free(&p, a);
    ipool_free(&p, b);
    CHECK(s_enters >= 4);
    CHECK_EQ(s_depth, 0);
    CHECK_EQ(s_bad_exit, 0);
    CHECK_EQ(s_primask, 0u);
}

TEST(nested_call_restores_disabled_state) {
    ipool_t p;
    REQUIRE(ipool_init(&p, s_mem, 4 * 32, 32, &kFake));
    const uint32_t outer = fake_enter(); /* caller already has interrupts disabled */
    void *a = ipool_alloc(&p);
    CHECK_EQ(s_primask, 1u);             /* must NOT have been re-enabled */
    ipool_free(&p, a);
    CHECK_EQ(s_primask, 1u);
    fake_exit(outer);
    CHECK_EQ(s_primask, 0u);
}

TEST(empty_pool_path_also_exits) {
    ipool_t p;
    REQUIRE(ipool_init(&p, s_mem, 32, 32, &kFake)); /* one block */
    void *a = ipool_alloc(&p);
    REQUIRE(a != NULL);
    CHECK(ipool_alloc(&p) == NULL);
    CHECK_EQ(s_depth, 0);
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

TEST(two_contexts_never_share_a_block) {
    REQUIRE(ipool_init(&s_shared, s_mem, sizeof s_mem, 32, &kMutex));
    pthread_t t1;
    pthread_t t2;
    pthread_create(&t1, NULL, hammer, (void *)(uintptr_t)0xA1);
    pthread_create(&t2, NULL, hammer, (void *)(uintptr_t)0xB2);
    void *r1 = NULL;
    void *r2 = NULL;
    pthread_join(t1, &r1);
    pthread_join(t2, &r2);
    CHECK(r1 == NULL && r2 == NULL);
    CHECK_EQ(ipool_free_count(&s_shared), sizeof s_mem / 32);
}
