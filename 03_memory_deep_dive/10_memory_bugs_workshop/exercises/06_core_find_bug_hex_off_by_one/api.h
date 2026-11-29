#ifndef HEX_API_H
#define HEX_API_H
#include <stddef.h>
#include <stdint.h>

int to_hex(const uint8_t *in, size_t n, char *out, size_t cap);
#endif
