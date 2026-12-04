/*
 * demo_ub_lock_order_inversion.c - DELIBERATE bug: two threads take two locks in opposite order
 *
 * Thread 1 locks A then B. Thread 2 locks B then A. If each gets its first lock before the
 * other gets its second, both wait forever: a deadlock.
 *
 *   thread 1: lock(A) ............ lock(B)  waits for thread 2
 *   thread 2:          lock(B) ... lock(A)  waits for thread 1
 *
 * This program runs the threads one after the other, so it never actually hangs. TSan's
 * deadlock detector still reports "lock-order-inversion (potential deadlock)": it records
 * which lock was held when another was taken, and finds the cycle A -> B -> A.
 * Fix: one global lock order (always A before B), documented next to the mutexes.
 *
 * EMB-EXPECT(tsan): lock-order-inversion
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=thread -pthread demo_ub_lock_order_inversion.c -o demo_ub_lock_order_inversion && setarch -R ./demo_ub_lock_order_inversion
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
    pthread_mutex_lock(&s_b); /* opposite order: this is the bug */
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
    printf("no deadlock this time  (the threads did not overlap; next time they might)\n");
    return 0;
}
