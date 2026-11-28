#ifndef FRAME_LENGTH_TERNARY_API_H
#define FRAME_LENGTH_TERNARY_API_H
#include <stddef.h>
#include <stdint.h>
#define FRAME_HEADER 4u
#define FLAG_HAS_CRC 0x80u
size_t frame_length(size_t payload_len, uint8_t flags);
#endif
