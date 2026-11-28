/*
 * demo_ub_lock_order_inversion.c - DELIBERATE deadlock hazard: one thread
 * takes A then B, another takes B then A. This run never actually deadlocks
 * (the threads run one after the other), but the next interleaving could.
 *
 * ThreadSanitizer's deadlock detector builds a lock-order graph and reports
 * the cycle anyway:
 *   WARNING: ThreadSanitizer: lock-order-inversion (potential deadlock)
 * The fix is a global lock order (always A before B), or acquiring both at
 * once with a deadlock-avoiding primitive (std::scoped_lock in C++).
 *
 * EMB-EXPECT(tsan): lock-order-inversion
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>

static pthread_mutex_t s_a = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t s_b = PTHREAD_MUTEX_INITIALIZER;

static void *a_then_b(void *arg) {
    (void)arg;
    pthread_mutex_lock(&s_a);
    pthread_mutex_lock(&s_b);
    pthread_mutex_unlock(&s_b);
    pthread_mutex_unlock(&s_a);
    return NULL;
}

static void *b_then_a(void *arg) {
    (void)arg;
    pthread_mutex_lock(&s_b);
    pthread_mutex_lock(&s_a);
    pthread_mutex_unlock(&s_a);
    pthread_mutex_unlock(&s_b);
    return NULL;
}

int main(void) {
    pthread_t t;
    pthread_create(&t, NULL, a_then_b, NULL);
    pthread_join(t, NULL);
    pthread_create(&t, NULL, b_then_a, NULL);
    pthread_join(t, NULL);
    puts("no deadlock this time");
    return 0;
}
