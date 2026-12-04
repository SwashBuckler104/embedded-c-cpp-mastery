/*
 * thread_basics.c - start threads, give each one its own work, collect results with join
 *
 * A thread is a second flow of execution inside the same program: same globals, same heap,
 * its own stack. C11 gives you threads in <threads.h>: thrd_create starts one, thrd_join
 * waits for it to finish. Join is also a synchronisation point: everything the thread wrote
 * is visible once thrd_join returns, so reading its results afterwards needs no lock.
 *
 *   main:      create -> create -> ... -> join(0) join(1) ... read results
 *   thread 0:            [sum slice 0]
 *   thread 1:                    [sum slice 1]
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g thread_basics.c -o thread_basics && ./thread_basics
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <threads.h>

enum { N = 100000, THREADS = 4 };

static int32_t s_data[N];

/* Each thread gets a pointer to its own slice_t: input range in, sum out. */
typedef struct {
    size_t begin;
    size_t end;
    int64_t sum; /* written only by the thread that owns this slice */
} slice_t;

/* A thread function takes one void * and returns an int. */
static int sum_slice(void *arg) {
    slice_t *s = arg; /* void * converts to slice_t * without a cast in C */
    int64_t acc = 0;
    for (size_t i = s->begin; i < s->end; i++) {
        acc += s_data[i];
    }
    s->sum = acc;
    return 0;
}

/* The int a thread returns comes back through thrd_join's second argument. */
static int square(void *arg) {
    const int x = *(const int *)arg;
    return x * x;
}

int main(void) {
    for (int32_t i = 0; i < N; i++) {
        s_data[i] = i % 10; /* 0..9 repeated: the sum is 45 per 10 values */
    }

    printf("--- 1. Split the work, one slice per thread ---\n");
    thrd_t tid[THREADS];
    slice_t work[THREADS];
    for (size_t t = 0; t < THREADS; t++) {
        work[t] = (slice_t){t * N / THREADS, (t + 1) * N / THREADS, 0};
        if (thrd_create(&tid[t], sum_slice, &work[t]) != thrd_success) {
            printf("thrd_create failed\n");
            return 1;
        }
    }
    printf("started %d threads; they now run at the same time as main\n", THREADS);

    printf("\n--- 2. Join waits for each thread, then its result is visible ---\n");
    int64_t total = 0;
    for (size_t t = 0; t < THREADS; t++) {
        thrd_join(tid[t], NULL); /* after this line work[t].sum is safe to read */
        printf("slice %zu: [%zu, %zu) sum = %lld\n", t, work[t].begin, work[t].end,
               (long long)work[t].sum);
        total += work[t].sum;
    }
    printf("total = %lld  (10000 groups of 0..9, 45 each)\n", (long long)total);

    printf("\n--- 3. A thread returns an int through join ---\n");
    int x = 12;
    thrd_t sq;
    if (thrd_create(&sq, square, &x) != thrd_success) {
        printf("thrd_create failed\n");
        return 1;
    }
    int result = 0;
    thrd_join(sq, &result);
    printf("square(12) returned %d  (bigger results go in a struct, as in section 1)\n",
           result);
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
 *   --- 3. A thread returns an int through join ---
 *   square(12) returned 144  (bigger results go in a struct, as in section 1)
 */
