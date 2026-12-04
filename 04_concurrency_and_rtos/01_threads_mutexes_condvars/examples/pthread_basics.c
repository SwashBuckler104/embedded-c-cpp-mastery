/*
 * pthread_basics.c - start threads, give each one its own work, collect results with join
 *
 * A thread is a second flow of execution inside the same program: same globals, same heap,
 * its own stack. pthread_create starts it; pthread_join waits for it to finish. Join is also
 * a synchronisation point: everything the thread wrote is visible to the caller once join
 * returns, so reading its results afterwards needs no lock.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread pthread_basics.c -o pthread_basics && ./pthread_basics
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { N = 100000, THREADS = 4 };

static int32_t s_data[N];

/* Each thread gets a pointer to its own slice_t: input range in, sum out. */
typedef struct {
    size_t begin;
    size_t end;
    int64_t sum; /* written only by the thread that owns this slice */
} slice_t;

static void *sum_slice(void *arg) {
    slice_t *s = arg; /* void * converts to slice_t * without a cast in C */
    int64_t acc = 0;
    for (size_t i = s->begin; i < s->end; i++) {
        acc += s_data[i];
    }
    s->sum = acc;
    return NULL;
}

/* A thread can also hand back a pointer through pthread_join's second argument. */
static void *square(void *arg) {
    int *x = arg;
    *x = *x * *x; /* write the answer into the caller's variable */
    return x;
}

int main(void) {
    for (int32_t i = 0; i < N; i++) {
        s_data[i] = i % 10; /* 0..9 repeated: the sum is 45 per 10 values */
    }

    printf("--- 1. Split the work, one slice per thread ---\n");
    pthread_t tid[THREADS];
    slice_t work[THREADS];
    for (size_t t = 0; t < THREADS; t++) {
        work[t] = (slice_t){t * N / THREADS, (t + 1) * N / THREADS, 0};
        if (pthread_create(&tid[t], NULL, sum_slice, &work[t]) != 0) {
            printf("pthread_create failed\n");
            return 1;
        }
    }
    printf("started %d threads; they now run at the same time as main\n", THREADS);

    printf("\n--- 2. Join waits for each thread, then its result is visible ---\n");
    int64_t total = 0;
    for (size_t t = 0; t < THREADS; t++) {
        pthread_join(tid[t], NULL); /* after this line work[t].sum is safe to read */
        printf("slice %zu: [%zu, %zu) sum = %lld\n", t, work[t].begin, work[t].end,
               (long long)work[t].sum);
        total += work[t].sum;
    }
    printf("total = %lld  (10000 groups of 0..9, 45 each)\n", (long long)total);

    printf("\n--- 3. A thread returns a pointer through join ---\n");
    int x = 12;
    pthread_t sq;
    if (pthread_create(&sq, NULL, square, &x) != 0) {
        printf("pthread_create failed\n");
        return 1;
    }
    void *ret = NULL;
    pthread_join(sq, &ret);
    printf("x = %d, returned pointer is &x: %s  (never return a pointer to the\n", x,
           ret == &x ? "yes" : "no");
    printf("  thread's own local variables: its stack is gone after it ends)\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Split the work, one slice per thread ---
 *   started 4 threads; they now run at the same time as main
 *
 *   --- 2. Join waits for each thread, then its result is visible ---
 *   slice 0: [0, 25000) sum = 112500
 *   slice 1: [25000, 50000) sum = 112500
 *   slice 2: [50000, 75000) sum = 112500
 *   slice 3: [75000, 100000) sum = 112500
 *   total = 450000  (10000 groups of 0..9, 45 each)
 *
 *   --- 3. A thread returns a pointer through join ---
 *   x = 144, returned pointer is &x: yes  (never return a pointer to the
 *     thread's own local variables: its stack is gone after it ends)
 */
