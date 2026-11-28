#ifndef FAST_MEMCPY_API_H
#define FAST_MEMCPY_API_H
#include <stddef.h>
void *fast_memcpy(void *restrict dst, const void *restrict src, size_t n);
size_t fast_memcpy_words_last(void);
#endif
