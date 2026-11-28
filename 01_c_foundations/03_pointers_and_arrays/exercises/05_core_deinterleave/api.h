#ifndef DEINTERLEAVE_API_H
#define DEINTERLEAVE_API_H
#include <stddef.h>
#include <stdint.h>
size_t deinterleave(const int16_t *in, size_t frames, size_t channels, size_t ch, int16_t *out);
#endif
