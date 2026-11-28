#ifndef F32_CLASSIFY_API_H
#define F32_CLASSIFY_API_H
#include <stdint.h>
typedef enum { F32_ZERO, F32_SUBNORMAL, F32_NORMAL, F32_INFINITE, F32_NAN } f32_class_t;
typedef struct {
    unsigned sign;
    int exponent;
    uint32_t mantissa;
} f32_parts_t;
f32_parts_t f32_decompose(float f);
f32_class_t f32_classify(float f);
#endif
