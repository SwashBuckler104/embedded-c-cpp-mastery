#ifndef CURSOR_API_H
#define CURSOR_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    const uint8_t *pos;
    const uint8_t *end;
    bool error;
} cursor_t;
uint8_t cur_u8(cursor_t *c);
uint16_t cur_be16(cursor_t *c);
uint32_t cur_be32(cursor_t *c);
#endif
