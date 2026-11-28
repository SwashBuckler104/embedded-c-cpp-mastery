#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

#include "api.h"

int32_t parallel_max(const int32_t *data, size_t n, unsigned nthreads) {
    (void)data;
    (void)n;
    (void)nthreads;
    return 0; /* TODO */
}
