#include <stddef.h>

#include "api.h"

static bool take(cursor_t *c, size_t n) {
    if (c->error || (size_t)(c->end - c->pos) < n) {
        c->error = true;
        return false;
    }
    return true;
}

uint8_t cur_u8(cursor_t *c) {
    if (!take(c, 1)) {
        return 0;
    }
    return *c->pos++; /* *(c->pos++): read, then advance */
}

uint16_t cur_be16(cursor_t *c) {
    if (!take(c, 2)) {
        return 0;
    }
    uint8_t hi = *c->pos++; /* one modification of c->pos per statement */
    uint8_t lo = *c->pos++;
    return (uint16_t)((unsigned)hi << 8 | lo);
}

uint32_t cur_be32(cursor_t *c) {
    if (!take(c, 4)) {
        return 0;
    }
    uint32_t hi = cur_be16(c);
    uint32_t lo = cur_be16(c);
    return hi << 16 | lo;
}
