#include <inttypes.h>
#include <stdio.h>

#include "api.h"

/* Append one formatted piece. Returns false once the buffer is full.
 * Bug was: snprintf returns the untruncated length, so after a truncation
 * pos > size, size - pos wrapped to ~2^64, and the next call wrote past the
 * end of buf. */
static bool append(size_t size, size_t *pos, int n) {
    if (n < 0 || (size_t)n >= size - *pos) {
        *pos = size - 1u; /* snprintf already truncated and terminated */
        return false;
    }
    *pos += (size_t)n;
    return true;
}

bool format_status(char *buf, size_t size, const motor_status_t *st) {
    size_t pos = 0;
    if (!append(size, &pos, snprintf(buf + pos, size - pos, "%s", st->name))) {
        return false;
    }
    if (!append(size, &pos, snprintf(buf + pos, size - pos, " rpm=%" PRId32, st->rpm))) {
        return false;
    }
    if (!append(size, &pos,
                snprintf(buf + pos, size - pos, " I=%" PRId32 "mA", st->current_ma))) {
        return false;
    }
    return append(size, &pos,
                  snprintf(buf + pos, size - pos, " fault=%u", (unsigned)st->fault));
}
