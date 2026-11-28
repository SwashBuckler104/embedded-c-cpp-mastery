#ifndef HEADER_CAST_API_H
#define HEADER_CAST_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint16_t type;
    uint16_t length;
    uint32_t seq;
} frame_hdr_t;
#define FRAME_HDR_SIZE 8u
bool parse_header(const uint8_t *p, size_t avail, frame_hdr_t *out);
#endif
