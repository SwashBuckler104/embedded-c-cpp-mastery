/*
 * pthread_basics.c - creating threads, passing them work through a struct,
 * and collecting results with join. pthread_join is also a synchronisation
 * point: everything the thread wrote happens-before join returns, so reading
 * its results afterwards needs no lock.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    const int32_t *data;
    size_t begin, end;
    int64_t sum; /* written only by its own thread */
} slice_t;

static void *sum_slice(void *arg) {
    slice_t *s = arg;
    int64_t acc = 0;
    for (size_t i = s->begin; i < s->end; i++) {
        acc += s->data[i];
    }
    s->sum = acc;
    return NULL;
}

TEST(split_work_and_join) {
    enum { N = 100000, T = 4 };
    static int32_t data[N];
    for (int32_t i = 0; i < N; i++) {
        data[i] = i % 1000 - 500;
    }
    pthread_t tid[T];
    slice_t work[T];
    for (size_t t = 0; t < T; t++) {
        work[t] = (slice_t){data, t * N / T, (t + 1) * N / T, 0};
        REQUIRE(pthread_create(&tid[t], NULL, sum_slice, &work[t]) == 0);
    }
    int64_t total = 0;
    for (size_t t = 0; t < T; t++) {
        pthread_join(tid[t], NULL); /* after this, work[t].sum is visible */
        total += work[t].sum;
    }
    int64_t expect = 0;
    for (size_t i = 0; i < N; i++) {
        expect += data[i];
    }
    CHECK_EQ(total, expect);
}
