/*
 * demo_ub_data_race.c - DELIBERATE data race: two threads increment a plain
 * int with no synchronisation. A data race is undefined behaviour in C11 and
 * C++11; in practice `counter++` is load/add/store and increments are lost.
 *
 * ThreadSanitizer reports:
 *   WARNING: ThreadSanitizer: data race ... Write of size 4 ... Previous write of size 4
 * with both threads' stacks. TSan detects the race even when the final count
 * happens to be right, because it tracks happens-before, not outcomes.
 *
 * EMB-EXPECT(tsan): ThreadSanitizer: data race
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>

static int s_counter;

static void *work(void *arg) {
    (void)arg;
    for (int i = 0; i < 100000; i++) {
        s_counter++; /* UB: unsynchronised read-modify-write from two threads */
    }
    return NULL;
}

int main(void) {
    pthread_t a;
    pthread_t b;
    pthread_create(&a, NULL, work, NULL);
    pthread_create(&b, NULL, work, NULL);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    printf("counter = %d (expected 200000)\n", s_counter);
    return 0;
}
