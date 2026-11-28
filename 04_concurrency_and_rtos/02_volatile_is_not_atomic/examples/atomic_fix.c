/*
 * atomic_fix.c - the same counter with C11 <stdatomic.h>. atomic_fetch_add
 * is a single indivisible read-modify-write (LOCK XADD on x86, an LDREX/STREX
 * retry loop on Cortex-M3+, a library call or interrupt masking on
 * Cortex-M0, which has no exclusive-access instructions).
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#include "emb_test.h"

static atomic_uint s_counter;

static void *bump(void *arg) {
    (void)arg;
    for (int i = 0; i < 200000; i++) {
        /* relaxed: a pure counter publishes no other data, so it needs no ordering */
        atomic_fetch_add_explicit(&s_counter, 1u, memory_order_relaxed);
    }
    return NULL;
}

TEST(atomic_counter_is_exact) {
    pthread_t a;
    pthread_t b;
    pthread_create(&a, NULL, bump, NULL);
    pthread_create(&b, NULL, bump, NULL);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    CHECK_EQ(atomic_load(&s_counter), 400000u);
    printf("atomic_uint lock-free on this target: %s\n",
           ATOMIC_INT_LOCK_FREE == 2 ? "always" : "not always");
    CHECK(atomic_is_lock_free(&s_counter));
}
