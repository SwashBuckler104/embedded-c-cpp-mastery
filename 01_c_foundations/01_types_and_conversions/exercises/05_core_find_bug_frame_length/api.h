#ifndef FRAME_LENGTH_API_H
#define FRAME_LENGTH_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define FRAME_HEADER 4u
#define MAX_PAYLOAD 256u
bool payload_length(uint16_t frame_len, size_t *out);
#endif
