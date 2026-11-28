#ifndef BYTE_MEMCPY_API_H
#define BYTE_MEMCPY_API_H
#include <stddef.h>
void *my_memcpy(void *restrict dst, const void *restrict src, size_t n);
#endif
