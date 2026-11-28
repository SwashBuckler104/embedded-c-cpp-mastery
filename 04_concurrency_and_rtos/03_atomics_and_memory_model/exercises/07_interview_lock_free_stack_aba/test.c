#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>

#include <unistd.h>

#include "api.h"
#include "emb_test.h"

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

TEST(single_threaded_order_and_tag) {
    lfs_init(&s_stack);
    uint32_t v;
    CHECK(!lfs_pop(&s_stack, &v));
    lfs_push(&s_stack, 3);
    lfs_push(&s_stack, 7);
    CHECK(lfs_pop(&s_stack, &v) && v == 7); /* LIFO */
    CHECK(lfs_pop(&s_stack, &v) && v == 3);
    CHECK(!lfs_pop(&s_stack, &v));
    CHECK_EQ(lfs_tag(&s_stack), 4u); /* two pushes + two successful pops */
}

TEST(concurrent_churn_never_hands_out_a_node_twice) {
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
    CHECK_EQ(atomic_load(&s_violations), 0);
    CHECK_EQ(lfs_tag(&s_stack) - tag0, atomic_load(&s_ops)); /* one tag step per operation */
    uint32_t count = 0;
    uint32_t v;
    while (count <= LFS_CAP && lfs_pop(&s_stack, &v)) { /* bounded: a cycle must not hang */
        count++;
    }
    CHECK_EQ(count, NODES); /* nothing lost, nothing duplicated */
}
