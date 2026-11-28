#ifndef OVERFLOW_PREDICATES_API_H
#define OVERFLOW_PREDICATES_API_H
#include <stdbool.h>
#include <stdint.h>
bool add_overflows(int32_t a, int32_t b);
bool negate_overflows(int32_t x);
bool doubling_overflows(int32_t x);
#endif
