#ifndef ALIGNED_MALLOC_API_H
#define ALIGNED_MALLOC_API_H
#include <stddef.h>
void *aligned_malloc(size_t size, size_t align);
void aligned_free(void *p);
#endif
