#ifndef HEXDUMP_API_H
#define HEXDUMP_API_H
#include <stddef.h>
#include <stdint.h>
size_t hexdump_line(const uint8_t *data, size_t n, uint32_t addr, char *out, size_t cap);
#endif
