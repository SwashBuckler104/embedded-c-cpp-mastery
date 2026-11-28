#ifndef Q16_OPS_API_H
#define Q16_OPS_API_H
#include <stdint.h>
#define Q16(x) ((int32_t)((x) * 65536.0))
int32_t q16_mul(int32_t a, int32_t b);
int32_t q16_div(int32_t a, int32_t b);
#endif
