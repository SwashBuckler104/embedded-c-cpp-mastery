#ifndef LAYOUT_CALC_API_H
#define LAYOUT_CALC_API_H
#include <stddef.h>
typedef struct {
    size_t size;
    size_t align;
} member_t;
size_t layout_struct(const member_t *m, size_t n, size_t *offsets, size_t *struct_align);
#endif
