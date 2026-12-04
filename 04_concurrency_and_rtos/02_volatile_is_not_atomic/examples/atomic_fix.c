/*
 * atomic_fix.c - the shared counter done right, with C11 <stdatomic.h>
 *
 * atomic_fetch_add reads, adds and writes back as one indivisible step: no other thread or
 * interrupt can slip in between. How the CPU does that depends on the target:
 *
 *   x86-64          one LOCK XADD instruction
 *   Cortex-M3/M4/M7 an LDREX/STREX loop (retry if someone else wrote in between)
 *   Cortex-M0       no such instructions: a library call that masks interrupts
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread atomic_fix.c -o atomic_fix && ./atomic_fix
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

static atomic_uint s_counter;

static void *bump(void *arg) {
    (void)arg;
    for (int i = 0; i < 200000; i++) {
        /* relaxed order: a pure counter publishes no other data, so no ordering is needed */
        atomic_fetch_add_explicit(&s_counter, 1u, memory_order_relaxed);
    }
    return NULL;
}

int main(void) {
    printf("--- 1. Two threads, 200000 increments each, nothing lost ---\n");
    pthread_t a;
    pthread_t b;
    pthread_create(&a, NULL, bump, NULL);
    pthread_create(&b, NULL, bump, NULL);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    const unsigned total = atomic_load(&s_counter);
    printf("counter = %u  (every read-modify-write was indivisible)\n", total);

    printf("\n--- 2. Lock-free means no hidden lock inside the atomic ---\n");
    printf("ATOMIC_INT_LOCK_FREE = %d  (2: always lock-free on this target)\n",
           ATOMIC_INT_LOCK_FREE);
    const _Bool lf = atomic_is_lock_free(&s_counter);
    printf("atomic_is_lock_free(&s_counter) = %s  (safe to use from a signal handler or ISR)\n",
           lf ? "true" : "false");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Two threads, 200000 increments each, nothing lost ---
 *   counter = 400000  (every read-modify-write was indivisible)
 *
 *   --- 2. Lock-free means no hidden lock inside the atomic ---
 *   ATOMIC_INT_LOCK_FREE = 2  (2: always lock-free on this target)
 *   atomic_is_lock_free(&s_counter) = true  (safe to use from a signal handler or ISR)
 */
