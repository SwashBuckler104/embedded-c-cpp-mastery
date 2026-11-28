#include <stdio.h>

#include "api.h"

/* The caller provides the storage: reentrant and safe to call twice in one expression. */
static void fmt_hex8(uint8_t v, char buf[5]) { snprintf(buf, 5, "0x%02X", (unsigned)v); }

void fmt_pair(uint8_t a, uint8_t b, char *out, size_t out_size) {
    char ha[5];
    char hb[5];
    fmt_hex8(a, ha);
    fmt_hex8(b, hb);
    snprintf(out, out_size, "%s-%s", ha, hb);
}
