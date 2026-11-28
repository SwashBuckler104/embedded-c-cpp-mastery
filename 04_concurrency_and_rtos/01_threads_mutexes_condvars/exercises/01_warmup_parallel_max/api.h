#ifndef PARALLEL_MAX_API_H
#define PARALLEL_MAX_API_H
#include <stddef.h>
#include <stdint.h>
int32_t parallel_max(const int32_t *data, size_t n, unsigned nthreads);
#endif
