#include <stdio.h>

#include "api.h"

/* Returns "0xNN" for v. */
static const char *fmt_hex8(uint8_t v) {
    static char buf[5];
    snprintf(buf, sizeof buf, "0x%02X", (unsigned)v);
    return buf;
}

void fmt_pair(uint8_t a, uint8_t b, char *out, size_t out_size) {
    snprintf(out, out_size, "%s-%s", fmt_hex8(a), fmt_hex8(b));
}
