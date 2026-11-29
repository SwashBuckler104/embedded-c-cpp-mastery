#ifndef TILED_TRANSPOSE_API_H
#define TILED_TRANSPOSE_API_H
#include <stddef.h>
#include <stdint.h>

void transpose(int32_t *dst, const int32_t *src, size_t n);

int32_t mem_read(const int32_t *p);
void mem_write(int32_t *p, int32_t v);
#endif
