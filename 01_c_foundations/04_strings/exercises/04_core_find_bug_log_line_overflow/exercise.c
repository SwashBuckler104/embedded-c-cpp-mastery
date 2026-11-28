#include <inttypes.h>
#include <stdio.h>

#include "api.h"

bool format_status(char *buf, size_t size, const motor_status_t *st) {
    size_t pos = 0;
    pos += (size_t)snprintf(buf + pos, size - pos, "%s", st->name);
    pos += (size_t)snprintf(buf + pos, size - pos, " rpm=%" PRId32, st->rpm);
    pos += (size_t)snprintf(buf + pos, size - pos, " I=%" PRId32 "mA", st->current_ma);
    pos += (size_t)snprintf(buf + pos, size - pos, " fault=%u", (unsigned)st->fault);
    return pos < size;
}
