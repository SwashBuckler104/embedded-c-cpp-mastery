#ifndef SELECT_APPLY_API_H
#define SELECT_APPLY_API_H
#include <stddef.h>
#include <stdint.h>
typedef int32_t (*unary_fn)(int32_t);
int32_t negate(int32_t x);
int32_t twice(int32_t x);
void apply_in_place(int32_t *v, size_t n, unary_fn f);
unary_fn op_by_name(const char *name);
int32_t compose(unary_fn f, unary_fn g, int32_t x);
#endif
