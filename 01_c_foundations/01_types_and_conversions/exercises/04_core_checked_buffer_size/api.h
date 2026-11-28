#ifndef BUFFER_BYTES_API_H
#define BUFFER_BYTES_API_H
#include <stdbool.h>
#include <stddef.h>
bool buffer_bytes(size_t count, size_t record_size, size_t header, size_t *out);
#endif
