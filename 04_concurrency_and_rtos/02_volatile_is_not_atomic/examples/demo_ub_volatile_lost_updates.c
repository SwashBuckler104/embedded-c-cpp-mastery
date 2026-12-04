/*
 * demo_ub_volatile_lost_updates.c - DELIBERATE undefined behaviour: volatile counter, two threads
 *
 * Two threads (standing in for an ISR and the main loop) each add 200000 to a volatile
 * counter. The result is usually less than 400000. volatile only makes the compiler perform
 * every load and store you wrote; `counter++` is still load, add, store, and the other thread
 * can run between them. volatile also adds no memory barrier, so on a multicore chip it
 * orders nothing. It is still a data race, which TSan reports as
 * "WARNING: ThreadSanitizer: data race". The fix is atomic_fix.c.
 *
 * EMB-EXPECT(tsan): ThreadSanitizer: data race
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=thread -pthread demo_ub_volatile_lost_updates.c -o demo_ub_volatile_lost_updates && setarch -R ./demo_ub_volatile_lost_updates
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>

static volatile unsigned s_counter;

static void *bump(void *arg) {
    (void)arg;
    for (int i = 0; i < 200000; i++) {
        s_counter++; /* UB: load, add, store - three steps, not one */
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
    const unsigned total = s_counter;
    printf("volatile counter = %u of 400000  (%s)\n", total,
           total == 400000u ? "lucky this time" : "updates were lost");
    return 0;
}
