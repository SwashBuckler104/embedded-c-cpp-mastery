/*
 * demo_ub_volatile_lost_updates.c - DELIBERATE data race: `volatile` does not
 * make `counter++` atomic. Two threads (standing in for an ISR and the main
 * loop) each add 200000; the result is usually less than 400000.
 *
 * volatile only forces every access to happen: the increment is still a
 * separate load, add and store, and another thread (or an interrupt) can run
 * between them. ThreadSanitizer reports:
 *   WARNING: ThreadSanitizer: data race
 * volatile also emits no memory barrier, so on a multicore it orders nothing.
 *
 * EMB-EXPECT(tsan): ThreadSanitizer: data race
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>

static volatile unsigned s_counter;

static void *bump(void *arg) {
    (void)arg;
    for (int i = 0; i < 200000; i++) {
        s_counter++; /* load, add, store: three steps, not one */
    }
    return NULL;
}

int main(void) {
    pthread_t a;
    pthread_t b;
    pthread_create(&a, NULL, bump, NULL);
    pthread_create(&b, NULL, bump, NULL);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    printf("volatile counter: %u of 400000 (%s)\n", s_counter,
           s_counter == 400000u ? "lucky this time" : "updates lost");
    return 0;
}
