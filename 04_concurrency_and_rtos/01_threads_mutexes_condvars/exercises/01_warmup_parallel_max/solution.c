#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>

#include "api.h"

typedef struct {
    const int32_t *data;
    size_t begin, end;
    int32_t result;
    bool has_result;
} slice_t;

static void *scan(void *arg) {
    slice_t *s = arg;
    for (size_t i = s->begin; i < s->end; i++) {
        if (!s->has_result || s->data[i] > s->result) {
            s->result = s->data[i];
            s->has_result = true;
        }
    }
    return NULL;
}

int32_t parallel_max(const int32_t *data, size_t n, unsigned nthreads) {
    pthread_t tid[16];
    slice_t work[16];
    if (nthreads > 16u) {
        nthreads = 16u;
    }
    for (unsigned t = 0; t < nthreads; t++) {
        work[t] = (slice_t){data, t * n / nthreads, (t + 1u) * n / nthreads, 0, false};
        if (pthread_create(&tid[t], NULL, scan, &work[t]) != 0) {
            scan(&work[t]); /* no thread available: do the slice here */
            tid[t] = pthread_self();
        }
    }
    bool have = false;
    int32_t best = 0;
    for (unsigned t = 0; t < nthreads; t++) {
        if (!pthread_equal(tid[t], pthread_self())) {
            pthread_join(tid[t], NULL);
        }
        if (work[t].has_result && (!have || work[t].result > best)) {
            best = work[t].result;
            have = true;
        }
    }
    return best;
}
