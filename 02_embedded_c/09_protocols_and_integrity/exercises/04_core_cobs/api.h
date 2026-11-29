#ifndef COBS_API_H
#define COBS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

size_t cobs_max_encoded(size_t n);
size_t cobs_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap);
bool cobs_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *out_len);
#endif
