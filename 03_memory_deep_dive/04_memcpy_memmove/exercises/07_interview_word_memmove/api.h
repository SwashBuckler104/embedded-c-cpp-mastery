#ifndef FAST_MEMMOVE_API_H
#define FAST_MEMMOVE_API_H
#include <stddef.h>
void *fast_memmove(void *dst, const void *src, size_t n);
size_t fast_memmove_words_last(void);
#endif
