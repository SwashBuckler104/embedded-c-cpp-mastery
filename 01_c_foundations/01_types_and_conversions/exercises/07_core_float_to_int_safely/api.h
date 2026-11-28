#ifndef FLOAT_TO_I16_API_H
#define FLOAT_TO_I16_API_H
#include <stdint.h>
typedef enum { CONV_OK, CONV_CLAMPED, CONV_NAN } conv_status_t;
conv_status_t float_to_i16(float in, int16_t *out);
#endif
